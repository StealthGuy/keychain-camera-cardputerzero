// SPDX-License-Identifier: MIT
//
// Where tests find repository data. On the CardputerZero the source tree is not there, so
// KEYRINGCAM_LOOKS_DIR can point at a copied assets/looks folder instead.

#pragma once

#include <cstdlib>
#include <filesystem>

inline std::filesystem::path builtin_looks_dir() {
  if (const char* dir = std::getenv("KEYRINGCAM_LOOKS_DIR")) {
    return dir;
  }
  return KEYRINGCAM_SOURCE_DIR "/assets/looks";
}
