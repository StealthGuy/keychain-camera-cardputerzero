// SPDX-License-Identifier: MIT
//
// LVGL for tests: initialised once, with no display unless a test asks for one.

#pragma once

#include <cstdint>
#include <string>

#include "lvgl.h"

inline void ensure_lvgl() {
  if (!lv_is_initialized()) {
    lv_init();
  }
}

inline std::string text(lv_subject_t* subject) { return lv_subject_get_string(subject); }
inline std::int32_t number(lv_subject_t* subject) { return lv_subject_get_int(subject); }
