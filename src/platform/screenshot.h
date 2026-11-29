// SPDX-License-Identifier: MIT
//
// Saves what is on screen as a PNG.

#pragma once

#include <ctime>
#include <filesystem>
#include <string>
#include <variant>

#include "lvgl.h"

namespace platform {

// $HOME/Pictures/Screenshots, or /tmp/Pictures/Screenshots without a usable HOME.
std::filesystem::path screenshots_folder();

// Saves `screen` as keyringcam_YYYYMMDD_HHMMSS.png in `folder` (created if needed).
// Returns the new file, or why it could not be saved.
std::variant<std::filesystem::path, std::string>
save_screenshot(lv_obj_t* screen, const std::filesystem::path& folder, const std::tm& when);

}  // namespace platform
