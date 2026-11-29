// SPDX-License-Identifier: MIT

#include "camera/libcamera_backend.h"

#include <libcamera/libcamera.h>
#include <sys/mman.h>

#include <array>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <utility>
#include <vector>

#include "photo/photo.h"

namespace keyringcam::camera {
namespace {

std::string errno_text(int negative_errno) { return std::strerror(-negative_errno); }

// One plane of a dmabuf, mapped read-only for the lifetime of this object.
class MappedPlane {
 public:
  MappedPlane(int fd, std::size_t offset, std::size_t length)
      : size_(offset + length),
        base_(mmap(nullptr, size_, PROT_READ, MAP_SHARED, fd, 0)),
        offset_(offset) {}
  ~MappedPlane() {
    if (valid()) {
      munmap(base_, size_);
    }
  }
  MappedPlane(const MappedPlane&)            = delete;
  MappedPlane& operator=(const MappedPlane&) = delete;
  MappedPlane(MappedPlane&&)                 = delete;
  MappedPlane& operator=(MappedPlane&&)      = delete;

  bool valid() const { return base_ != MAP_FAILED; }
  const std::uint8_t* data() const { return static_cast<const std::uint8_t*>(base_) + offset_; }

 private:
  std::size_t size_;
  void* base_;
  std::size_t offset_;
};

class LibcameraBackend : public CameraBackend {
 public:
  LibcameraBackend() = default;
  ~LibcameraBackend() override { shutdown_(); }
  LibcameraBackend(const LibcameraBackend&)            = delete;
  LibcameraBackend& operator=(const LibcameraBackend&) = delete;
  LibcameraBackend(LibcameraBackend&&)                 = delete;
  LibcameraBackend& operator=(LibcameraBackend&&)      = delete;

  // Takes the first camera, asks for a viewfinder and a still stream, checks that the camera
  // gives exactly those, and reserves their buffers. On any failure the camera is released.
  std::optional<std::string> configure(const CameraConfig& config) override {
    if (manager_ || stopped_) {
      return std::string("the camera can only be configured once");
    }
    std::optional<std::string> error = acquire_camera_();
    if (!error) {
      error = configure_streams_(config);
    }
    if (!error) {
      error = allocate_buffers_();
    }
    if (error) {
      return release_with_(*error);
    }
    camera_->requestCompleted.connect(this, &LibcameraBackend::on_request_completed_);
    return std::nullopt;
  }

  std::optional<std::string> start(PreviewCallback on_preview) override {
    if (!allocator_ || started_ || stopped_) {
      return std::string("the camera is not configured");
    }
    if (const int ret = camera_->start(); ret < 0) {
      return "cannot start the camera: " + errno_text(ret);
    }
    const std::scoped_lock lock(mutex_);
    started_ = true;
    if (!on_preview) {
      return std::nullopt;  // stills only: the viewfinder stream stays idle
    }
    on_preview_ = std::move(on_preview);
    // One request per viewfinder buffer, requeued as each frame completes.
    for (const auto& buffer : allocator_->buffers(preview_stream_)) {
      std::unique_ptr<libcamera::Request> request = camera_->createRequest();
      if (!request || request->addBuffer(preview_stream_, buffer.get()) < 0 ||
          camera_->queueRequest(request.get()) < 0) {
        return std::string("cannot start the viewfinder");
      }
      preview_requests_.push_back(std::move(request));
    }
    return std::nullopt;
  }

  std::optional<std::string> request_still(StillCallback done) override {
    const std::scoped_lock lock(mutex_);
    if (!started_ || stopping_) {
      return std::string("the camera is not running");
    }
    if (pending_) {
      return std::string("a photo is already being taken");
    }
    if (!still_request_) {
      still_request_ = camera_->createRequest();
      if (!still_request_ ||
          still_request_->addBuffer(still_stream_, allocator_->buffers(still_stream_)[0].get()) <
              0) {
        still_request_.reset();
        return std::string("cannot create a photo request");
      }
    } else {
      still_request_->reuse(libcamera::Request::ReuseBuffers);
    }
    pending_ = std::move(done);
    if (const int ret = camera_->queueRequest(still_request_.get()); ret < 0) {
      pending_ = nullptr;
      return "cannot queue the photo request: " + errno_text(ret);
    }
    return std::nullopt;
  }

  void stop() noexcept override { shutdown_(); }

 private:
  // Non-virtual so the destructor can call it.
  void shutdown_() noexcept {
    {
      std::unique_lock<std::mutex> lock(mutex_);
      stopping_ = true;
      pending_  = nullptr;
      callback_done_.wait(lock, [this] { return !in_callback_; });
    }
    // From here on completions see `stopping_` and return without calling anyone.
    if (started_) {
      camera_->stop();
      started_ = false;
    }
    preview_requests_.clear();
    on_preview_ = nullptr;
    if (camera_) {
      camera_->requestCompleted.disconnect(this);
    }
    still_request_.reset();
    allocator_.reset();
    if (acquired_) {
      camera_->release();
      acquired_ = false;
    }
    camera_.reset();
    configuration_.reset();
    manager_.reset();
    stopped_ = true;
  }

  std::optional<std::string> acquire_camera_() {
    manager_ = std::make_unique<libcamera::CameraManager>();
    if (const int ret = manager_->start(); ret < 0) {
      return "cannot start libcamera: " + errno_text(ret);
    }
    if (manager_->cameras().empty()) {
      return std::string("no camera found");
    }
    camera_ = manager_->cameras().front();
    if (camera_->acquire() < 0) {
      return std::string("the camera is in use by another app");
    }
    acquired_ = true;
    return std::nullopt;
  }

  std::optional<std::string> configure_streams_(const CameraConfig& config) {
    configuration_ = camera_->generateConfiguration(
        {libcamera::StreamRole::Viewfinder, libcamera::StreamRole::StillCapture});
    if (!configuration_ || configuration_->size() != 2) {
      return std::string("the camera cannot stream a viewfinder and stills together");
    }
    libcamera::StreamConfiguration& preview = configuration_->at(0);
    preview.pixelFormat                     = libcamera::formats::YUYV;  // the ISP has no RGB565
    preview.size                            = {static_cast<unsigned>(config.preview.width),
                                               static_cast<unsigned>(config.preview.height)};
    preview.bufferCount                     = 2;
    libcamera::StreamConfiguration& still   = configuration_->at(1);
    still.pixelFormat                       = libcamera::formats::YUV420;
    still.size                              = {static_cast<unsigned>(config.still.width),
                                               static_cast<unsigned>(config.still.height)};
    still.bufferCount                       = 1;
    // The CardputerZero's IMX219 is mounted upside down; the sensor flips at no cost.
    configuration_->orientation = libcamera::Orientation::Rotate180;

    const auto wanted_still = still.size;
    if (configuration_->validate() == libcamera::CameraConfiguration::Invalid) {
      return std::string("the camera rejected the configuration");
    }
    if (configuration_->orientation != libcamera::Orientation::Rotate180) {
      return std::string("the camera cannot rotate its image by 180 degrees");
    }
    if (preview.pixelFormat != libcamera::formats::YUYV) {
      return "the camera cannot stream a YUYV viewfinder (it offers " + preview.toString() + ")";
    }
    if (still.size != wanted_still || still.pixelFormat != libcamera::formats::YUV420) {
      return "the camera cannot take " + wanted_still.toString() + " YUV420 stills (it offers " +
             still.toString() + ")";
    }
    if (const int ret = camera_->configure(configuration_.get()); ret < 0) {
      return "cannot configure the camera: " + errno_text(ret);
    }
    still_stream_   = still.stream();
    still_size_     = still.size;
    still_stride_   = still.stride;
    preview_stream_ = preview.stream();
    preview_size_   = preview.size;
    preview_stride_ = preview.stride;
    return std::nullopt;
  }

  std::optional<std::string> allocate_buffers_() {
    allocator_ = std::make_unique<libcamera::FrameBufferAllocator>(camera_);
    for (libcamera::StreamConfiguration& stream_config : *configuration_) {
      if (const int ret = allocator_->allocate(stream_config.stream()); ret < 0) {
        return "not enough camera memory for " + stream_config.toString() +
               " buffers: " + errno_text(ret);
      }
    }
    return std::nullopt;
  }

  std::string release_with_(std::string error) {
    stop();
    return error;
  }

  // After start() libcamera delivers "startup" frames while exposure and white balance
  // settle. They are not photos yet: queue the request again and wait for a settled frame.
  // The session's deadline still bounds the wait.
  static bool is_startup_frame(const libcamera::Request& request, libcamera::Stream* stream) {
    const libcamera::FrameBuffer* buffer = request.findBuffer(stream);
    return request.status() == libcamera::Request::RequestComplete && buffer != nullptr &&
           buffer->metadata().status == libcamera::FrameMetadata::FrameStartup;
  }

  void on_request_completed_(libcamera::Request* request) {
    if (request != still_request_.get()) {
      on_preview_completed_(request);
      return;
    }
    StillCallback done;
    {
      const std::scoped_lock lock(mutex_);
      if (stopping_ || !pending_) {
        return;
      }
      if (is_startup_frame(*request, still_stream_)) {
        request->reuse(libcamera::Request::ReuseBuffers);
        if (camera_->queueRequest(request) == 0) {
          return;
        }
      }
      done         = std::move(pending_);
      pending_     = nullptr;
      in_callback_ = true;
    }
    done(read_still_(*request));
    {
      const std::scoped_lock lock(mutex_);
      in_callback_ = false;
    }
    callback_done_.notify_all();
  }

  // Runs on libcamera's thread. Startup frames are shown too: they are only a little off in
  // exposure, which is fine for a viewfinder.
  void on_preview_completed_(libcamera::Request* request) {
    {
      const std::scoped_lock lock(mutex_);
      if (stopping_) {
        return;
      }
      in_callback_ = true;
    }
    if (read_preview_(*request)) {
      on_preview_(preview_frame_);
    }
    {
      const std::scoped_lock lock(mutex_);
      in_callback_ = false;
      if (!stopping_) {
        request->reuse(libcamera::Request::ReuseBuffers);
        camera_->queueRequest(request);
      }
    }
    callback_done_.notify_all();
  }

  // Converts the YUYV viewfinder image into the RGB565 preview_frame_.
  bool read_preview_(const libcamera::Request& request) {
    const libcamera::FrameBuffer* buffer = request.findBuffer(preview_stream_);
    if (request.status() != libcamera::Request::RequestComplete || buffer == nullptr ||
        buffer->metadata().status == libcamera::FrameMetadata::FrameError ||
        buffer->metadata().status == libcamera::FrameMetadata::FrameCancelled) {
      return false;
    }
    const libcamera::FrameBuffer::Plane& plane = buffer->planes()[0];
    const MappedPlane mapped(plane.fd.get(), plane.offset, plane.length);
    if (!mapped.valid()) {
      return false;
    }
    photo::yuyv_to_rgb565(mapped.data(),
                          preview_stride_,
                          static_cast<int>(preview_size_.width),
                          static_cast<int>(preview_size_.height),
                          preview_frame_);
    return true;
  }

  // Copies the YUV420 still into a tightly packed I420 frame (no row padding).
  StillResult read_still_(const libcamera::Request& request) const {
    if (request.status() != libcamera::Request::RequestComplete) {
      return std::string("the photo was cancelled");
    }
    const libcamera::FrameBuffer* buffer = request.findBuffer(still_stream_);
    if (buffer == nullptr) {
      return std::string("the camera returned no photo buffer");
    }
    if (buffer->metadata().status != libcamera::FrameMetadata::FrameSuccess) {
      return "the camera returned a damaged photo (frame status " +
             std::to_string(static_cast<int>(buffer->metadata().status)) + ", sequence " +
             std::to_string(buffer->metadata().sequence) + ")";
    }
    return copy_still_(*buffer);
  }

  // Copies the Y, U and V planes into one packed I420 frame, leaving out row padding.
  StillResult copy_still_(const libcamera::FrameBuffer& buffer) const {
    const std::size_t width         = still_size_.width;
    const std::size_t height        = still_size_.height;
    const std::size_t stride        = still_stride_;
    const std::size_t chroma_stride = stride / 2;
    const auto& planes              = buffer.planes();

    // Three planes (Y, U, V) or one plane holding all three in that order.
    struct Component {
      std::size_t offset;
      std::size_t stride;
      std::size_t width;
      std::size_t height;
      std::size_t plane;
    };
    const bool split                          = planes.size() == 3;
    const std::size_t u_at                    = split ? 0 : stride * height;
    const std::size_t v_at                    = split ? 0 : u_at + chroma_stride * (height / 2);
    const std::array<Component, 3> components = {{
        {0, stride, width, height, 0},
        {u_at, chroma_stride, width / 2, height / 2, split ? 1U : 0U},
        {v_at, chroma_stride, width / 2, height / 2, split ? 2U : 0U},
    }};
    if (planes.empty() || (!split && planes.size() != 1)) {
      return std::string("unexpected photo buffer layout");
    }

    Frame frame{{static_cast<int>(width), static_cast<int>(height)}, {}};
    frame.bytes.reserve(width * height * 3 / 2);
    for (const Component& component : components) {
      const libcamera::FrameBuffer::Plane& plane = planes[component.plane];
      const MappedPlane mapped(plane.fd.get(), plane.offset, plane.length);
      if (!mapped.valid()) {
        return std::string("cannot read the photo buffer");
      }
      for (std::size_t row = 0; row < component.height; ++row) {
        const std::uint8_t* line = mapped.data() + component.offset + row * component.stride;
        frame.bytes.insert(frame.bytes.end(), line, line + component.width);
      }
    }
    return frame;
  }

  std::unique_ptr<libcamera::CameraManager> manager_;
  std::shared_ptr<libcamera::Camera> camera_;
  std::unique_ptr<libcamera::CameraConfiguration> configuration_;
  std::unique_ptr<libcamera::FrameBufferAllocator> allocator_;
  std::unique_ptr<libcamera::Request> still_request_;
  libcamera::Stream* still_stream_   = nullptr;
  libcamera::Stream* preview_stream_ = nullptr;
  libcamera::Size preview_size_;
  unsigned preview_stride_ = 0;
  std::vector<std::unique_ptr<libcamera::Request>> preview_requests_;
  PreviewCallback on_preview_;  // set before streaming, cleared after stop: no lock needed
  Frame preview_frame_;         // only touched on libcamera's thread
  libcamera::Size still_size_;
  unsigned still_stride_ = 0;
  bool acquired_         = false;
  bool started_          = false;
  bool stopped_          = false;

  std::mutex mutex_;  // guards the fields below, shared with libcamera's thread
  std::condition_variable callback_done_;
  StillCallback pending_;
  bool stopping_    = false;
  bool in_callback_ = false;
};

}  // namespace

std::unique_ptr<CameraBackend> make_libcamera_backend() {
  return std::make_unique<LibcameraBackend>();
}

}  // namespace keyringcam::camera
