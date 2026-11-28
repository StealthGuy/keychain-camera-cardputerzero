// SPDX-License-Identifier: MIT

#include "ui/gallery.h"

#include <utility>

namespace keyringcam::ui {

void Gallery::set_photos(std::vector<std::filesystem::path> photos) {
  photos_ = std::move(photos);
  index_  = 0;
}

bool Gallery::empty() const { return photos_.empty(); }

const std::filesystem::path& Gallery::current() const { return photos_[index_]; }

std::string Gallery::position() const {
  if (photos_.empty()) {
    return {};
  }
  return std::to_string(index_ + 1) + "/" + std::to_string(photos_.size());
}

void Gallery::newer() {
  if (index_ > 0) {
    --index_;
  }
}

void Gallery::older() {
  if (index_ + 1 < photos_.size()) {
    ++index_;
  }
}

}  // namespace keyringcam::ui
