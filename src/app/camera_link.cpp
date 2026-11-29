// SPDX-License-Identifier: MIT

#include "app/camera_link.h"

#include <future>
#include <utility>
#include <variant>

#include "logger/logger.h"
#include "photo/photo.h"

namespace app {

using keyringcam::camera::Frame;

std::tm local_time_now() {
  const std::time_t now = std::time(nullptr);
  std::tm local{};
  localtime_r(&now, &local);
  return local;
}

CameraLink::CameraLink(viewmodel::CameraViewModel& camera,
                       std::unique_ptr<keyringcam::camera::CameraBackend> backend,
                       std::filesystem::path photos_folder,
                       std::function<std::tm()> now)
    : camera_(camera),
      photos_folder_(std::move(photos_folder)),
      now_(std::move(now)) {
  if (!backend) {
    return;
  }
  session_ =
      std::make_unique<keyringcam::camera::CameraSession>(std::move(backend),
                                                          keyringcam::camera::DEFAULT_CONFIG);
  if (auto error = session_->start([this](const Frame& frame) { frames_.put(frame); })) {
    logger::warn("camera unavailable: {}", *error);
    session_.reset();
    return;
  }
  camera_.set_viewfinder(&frames_);
  camera_.set_photo_handler([this](const keyringcam::looks::CubeLut* look) {
    return std::async(std::launch::async, [this, look] { return take_photo_(look); });
  });
}

CameraLink::~CameraLink() {
  camera_.wait_for_photo();
  camera_.set_photo_handler({});
  camera_.set_viewfinder(nullptr);
  session_.reset();  // stops the camera: no frame arrives after this
}

bool CameraLink::running() const { return session_ != nullptr; }

// Runs on its own thread. Messages are short: they are shown under the look's name.
std::optional<std::string> CameraLink::take_photo_(const keyringcam::looks::CubeLut* look) {
  const keyringcam::camera::StillResult still = session_->capture_still(STILL_TIMEOUT);
  if (const auto* error = std::get_if<std::string>(&still)) {
    logger::warn("photo failed: {}", *error);
    return std::string("Camera error");
  }
  const auto saved =
      keyringcam::photo::save_photo(std::get<Frame>(still), look, photos_folder_, now_());
  if (const auto* error = std::get_if<std::string>(&saved)) {
    logger::warn("photo not saved: {}", *error);
    return std::string("Not saved");
  }
  logger::info("photo saved: {}", std::get<std::filesystem::path>(saved).string());
  return std::nullopt;
}

}  // namespace app
