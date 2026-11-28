// SPDX-License-Identifier: MIT

#include "photo/photo.h"

#include <array>
#include <cerrno>
#include <cmath>
#include <csetjmp>
#include <cstdio>
#include <cstring>

#include "looks/apply_lut.h"
#include "photo/jpeg.h"

namespace keyringcam::photo {
namespace {

namespace fs = std::filesystem;

std::uint8_t to_byte(float value) {
  if (!(value > 0.0F)) {
    return 0;
  }
  return value >= 255.0F ? 255 : static_cast<std::uint8_t>(std::lround(value));
}

// libjpeg reports errors through error_exit; jump back instead of exiting the process.
struct JpegError {
  jpeg_error_mgr base;
  std::jmp_buf jump;
  std::array<char, JMSG_LENGTH_MAX> message;
};

[[noreturn]] void on_jpeg_error(j_common_ptr info) {
  auto* error = reinterpret_cast<JpegError*>(info->err);
  (*info->err->format_message)(info, error->message.data());
  // libjpeg's documented error path; see encode() for why this is safe here.
  // NOLINTNEXTLINE(cert-err52-cpp,modernize-avoid-setjmp-longjmp)
  std::longjmp(error->jump, 1);
}

// Only trivially destructible state lives in this frame, so longjmp skips nothing.
bool encode(FILE* file, const Image& image, int quality, JpegError& error) {
  jpeg_compress_struct info{};
  info.err              = jpeg_std_error(&error.base);
  error.base.error_exit = on_jpeg_error;
  // NOLINTNEXTLINE(cert-err52-cpp,modernize-avoid-setjmp-longjmp): see on_jpeg_error
  if (setjmp(error.jump) != 0) {
    jpeg_destroy_compress(&info);
    return false;
  }
  jpeg_create_compress(&info);
  jpeg_stdio_dest(&info, file);
  info.image_width      = static_cast<JDIMENSION>(image.width);
  info.image_height     = static_cast<JDIMENSION>(image.height);
  info.input_components = 3;
  info.in_color_space   = JCS_RGB;
  jpeg_set_defaults(&info);
  jpeg_set_quality(&info, quality, TRUE);
  jpeg_start_compress(&info, TRUE);
  const auto stride = static_cast<std::size_t>(image.width) * 3;
  while (info.next_scanline < info.image_height) {
    // libjpeg's API takes a non-const row pointer but only reads it.
    auto* row = const_cast<JSAMPLE*>(image.rgb.data() + info.next_scanline * stride);
    jpeg_write_scanlines(&info, &row, 1);
  }
  jpeg_finish_compress(&info);
  jpeg_destroy_compress(&info);
  return true;
}

// Full-range BT.601 (JPEG) YCbCr to RGB, with one lookup table per chroma term.
class Bt601 {
 public:
  Bt601() {
    for (int c = 0; c < 256; ++c) {
      const auto d = static_cast<float>(c - 128);
      const auto i = static_cast<std::size_t>(c);
      red_v_[i]    = 1.402F * d;
      green_u_[i]  = -0.344136F * d;
      green_v_[i]  = -0.714136F * d;
      blue_u_[i]   = 1.772F * d;
    }
  }

  void to_rgb(std::uint8_t y, std::uint8_t u, std::uint8_t v, std::uint8_t* rgb) const {
    const float luma = y;
    rgb[0]           = to_byte(luma + red_v_[v]);
    rgb[1]           = to_byte(luma + green_u_[u] + green_v_[v]);
    rgb[2]           = to_byte(luma + blue_u_[u]);
  }

 private:
  std::array<float, 256> red_v_{}, green_u_{}, green_v_{}, blue_u_{};
};

const Bt601& bt601() {
  static const Bt601 TABLES;
  return TABLES;
}

}  // namespace

std::optional<Image> i420_to_rgb(const camera::Frame& frame) {
  const int width  = frame.size.width;
  const int height = frame.size.height;
  const auto w     = static_cast<std::size_t>(width);
  const auto h     = static_cast<std::size_t>(height);
  if (width <= 0 || height <= 0 || width % 2 != 0 || height % 2 != 0 ||
      frame.bytes.size() != w * h * 3 / 2) {
    return std::nullopt;
  }

  const Bt601& tables      = bt601();
  const std::uint8_t* luma = frame.bytes.data();
  const std::uint8_t* u    = luma + w * h;
  const std::uint8_t* v    = u + (w / 2) * (h / 2);
  Image image{width, height, std::vector<std::uint8_t>(w * h * 3)};
  std::uint8_t* out = image.rgb.data();
  for (std::size_t y = 0; y < h; ++y) {
    for (std::size_t x = 0; x < w; ++x) {
      const std::size_t chroma = (y / 2) * (w / 2) + x / 2;
      tables.to_rgb(luma[y * w + x], u[chroma], v[chroma], out);
      out += 3;
    }
  }
  return image;
}

void yuyv_to_rgb565(const std::uint8_t* yuyv,
                    std::size_t stride,
                    int width,
                    int height,
                    camera::Frame& out) {
  const Bt601& tables = bt601();
  const auto w        = static_cast<std::size_t>(width);
  const auto h        = static_cast<std::size_t>(height);
  out.size            = {width, height};
  out.bytes.resize(w * h * 2);
  std::uint8_t* dst = out.bytes.data();
  for (std::size_t y = 0; y < h; ++y) {
    const std::uint8_t* src = yuyv + y * stride;
    for (std::size_t x = 0; x < w; ++x) {
      const std::uint8_t* pair = src + (x / 2) * 4;  // Y0 U Y1 V
      std::array<std::uint8_t, 3> rgb{};
      tables.to_rgb(pair[(x % 2) * 2], pair[1], pair[3], rgb.data());
      const unsigned red   = rgb[0];
      const unsigned green = rgb[1];
      const unsigned blue  = rgb[2];
      const unsigned pixel = ((red >> 3U) << 11U) | ((green >> 2U) << 5U) | (blue >> 3U);
      *dst++               = static_cast<std::uint8_t>(pixel & 0xFFU);  // native little-endian
      *dst++               = static_cast<std::uint8_t>(pixel >> 8U);
    }
  }
}

void apply_look(Image& image, const looks::CubeLut& lut) {
  std::array<float, 256> unit{};
  for (std::size_t i = 0; i < unit.size(); ++i) {
    unit[i] = static_cast<float>(i) / 255.0F;
  }
  for (std::size_t i = 0; i + 2 < image.rgb.size(); i += 3) {
    const looks::Rgb out =
        looks::apply_lut(lut, {unit[image.rgb[i]], unit[image.rgb[i + 1]], unit[image.rgb[i + 2]]});
    image.rgb[i]     = to_byte(out.r * 255.0F);
    image.rgb[i + 1] = to_byte(out.g * 255.0F);
    image.rgb[i + 2] = to_byte(out.b * 255.0F);
  }
}

std::optional<std::string> write_jpeg(const fs::path& path, const Image& image, int quality) {
  FILE* file = std::fopen(path.c_str(), "wb");
  if (file == nullptr) {
    return "cannot create " + path.string() + ": " + std::strerror(errno);
  }
  JpegError error{};
  const bool encoded = encode(file, image, quality, error);
  const bool closed  = std::fclose(file) == 0;
  if (encoded && closed) {
    return std::nullopt;
  }
  std::error_code ignored;
  fs::remove(path, ignored);
  return encoded ? "cannot finish writing " + path.string()
                 : std::string("cannot encode the photo: ") + error.message.data();
}

fs::path next_photo_path(const fs::path& folder, const std::tm& when) {
  std::array<char, 32> stamp{};
  std::strftime(stamp.data(), stamp.size(), "KC_%Y%m%d_%H%M%S", &when);
  fs::path path = folder / (std::string(stamp.data()) + ".jpg");
  for (int n = 2; fs::exists(path); ++n) {
    path = folder / (std::string(stamp.data()) + "_" + std::to_string(n) + ".jpg");
  }
  return path;
}

std::variant<fs::path, std::string> save_photo(const camera::Frame& frame,
                                               const looks::CubeLut* look,
                                               const fs::path& folder,
                                               const std::tm& when) {
  std::optional<Image> image = i420_to_rgb(frame);
  if (!image.has_value()) {
    return std::string("the camera frame has the wrong size");
  }
  if (look != nullptr) {
    apply_look(*image, *look);
  }
  std::error_code error;
  fs::create_directories(folder, error);
  if (error) {
    return "cannot create " + folder.string() + ": " + error.message();
  }
  fs::path path = next_photo_path(folder, when);
  if (auto failure = write_jpeg(path, *image, JPEG_QUALITY)) {
    return *failure;
  }
  return path;
}

}  // namespace keyringcam::photo
