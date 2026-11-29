// SPDX-License-Identifier: MIT
//
// The gallery page: the photo where the viewfinder is, its position ("2/12") beside it, or
// the whole photo over the full screen.

#pragma once

#include "view/object.h"
#include "view/screens/page_screen.h"
#include "view/widgets/rgb565_image.h"

namespace view {

class GalleryScreen : public PageScreen {
 public:
  static constexpr int PHOTO_WIDTH  = 144;  // where the viewfinder is
  static constexpr int PHOTO_HEIGHT = 108;
  static constexpr int FULL_WIDTH   = 226;  // the whole 4:3 photo, as tall as the screen
  static constexpr int FULL_HEIGHT  = 170;

  GalleryScreen(viewmodel::AppViewModel& app, platform::Assets& assets);

  const Rgb565Image& photo() const;
  const Rgb565Image& full_photo() const;
  bool full_screen() const;
  void refresh();  // draws the photo the gallery shows, small or full screen
 private:
  viewmodel::GalleryViewModel& gallery_;
  Rgb565Image photo_;
  lv_obj_t* full_screen_;  // black, over everything, holding full_photo_
  Rgb565Image full_photo_;
};

}  // namespace view
