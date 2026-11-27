// SPDX-License-Identifier: MIT
//
// From camera frame to JPEG file: colour conversion, the look, encoding and naming.

#pragma once

#include <cstdint>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "camera/camera_backend.h"
#include "looks/cube_lut.h"

namespace keyringcam::photo {

constexpr int JPEG_QUALITY = 90;

struct Image {
  int width  = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;  // RGB888, rows packed
};

// Converts a packed I420 frame (full-range BT.601, as used by JPEG) to RGB888.
// Returns nullopt when the frame size does not match its dimensions.
std::optional<Image> i420_to_rgb(const camera::Frame& frame);

// Applies a look to every pixel.
void apply_look(Image& image, const looks::CubeLut& lut);

// Writes `image` as a JPEG file. Returns an error message on failure.
std::optional<std::string> write_jpeg(const std::filesystem::path& path,
                                      const Image& image,
                                      int quality);

// KC_YYYYMMDD_HHMMSS.jpg inside `folder`, with _2, _3... added if the name is taken.
std::filesystem::path next_photo_path(const std::filesystem::path& folder, const std::tm& when);

// Converts `frame`, applies `look` when not null and saves it in `folder` (created if needed).
// Returns the path of the new photo or an error message.
std::variant<std::filesystem::path, std::string> save_photo(const camera::Frame& frame,
                                                            const looks::CubeLut* look,
                                                            const std::filesystem::path& folder,
                                                            const std::tm& when);

}  // namespace keyringcam::photo
