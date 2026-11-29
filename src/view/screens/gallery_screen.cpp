// SPDX-License-Identifier: MIT

#include "view/screens/gallery_screen.h"

#include <algorithm>
#include <variant>

#include "photo/album.h"
#include "platform/assets.h"
#include "ui/viewfinder.h"
#include "view/theme.h"

namespace view {
namespace {

// Shows `photo` (or black for none), decoded at the smallest JPEG scale that covers `image`.
void draw(Rgb565Image& image, const std::filesystem::path* photo) {
  std::vector<std::uint16_t>& pixels = image.pixels();
  std::fill(pixels.begin(), pixels.end(), 0);
  if (photo != nullptr) {
    const auto preview = keyringcam::photo::read_preview(*photo, image.width(), image.height());
    if (const auto* frame = std::get_if<keyringcam::camera::Frame>(&preview)) {
      keyringcam::ui::fit_frame(*frame, image.width(), image.height(), pixels);
    }
  }
  image.refresh();
}

void changed(lv_observer_t* observer, lv_subject_t*) {
  static_cast<GalleryScreen*>(lv_observer_get_user_data(observer))->refresh();
}

}  // namespace

GalleryScreen::GalleryScreen(viewmodel::AppViewModel& app, platform::Assets& assets)
    : PageScreen(app, assets),
      gallery_(app.gallery()),
      photo_(content(), PHOTO_WIDTH, PHOTO_HEIGHT),
      full_screen_(make_box(root(), SCREEN_WIDTH, SCREEN_HEIGHT)),  // made last: on top
      full_photo_(full_screen_, FULL_WIDTH, FULL_HEIGHT) {
  lv_obj_set_pos(photo_.obj(), 4, 1);
  lv_obj_set_style_bg_color(full_screen_, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(full_screen_, LV_OPA_COVER, 0);
  lv_obj_center(full_photo_.obj());

  lv_obj_t* position = lv_label_create(content());
  lv_obj_set_style_text_font(position, assets.text_font(18), 0);
  lv_obj_set_pos(position, 156, 14);
  lv_label_bind_text(position, gallery_.position_subject(), nullptr);
  bind_theme(position, app.dark_mode_subject(), Role::TEXT);

  lv_subject_add_observer_obj(gallery_.position_subject(), changed, full_screen_, this);
  lv_subject_add_observer_obj(gallery_.fullscreen_subject(), changed, full_screen_, this);
}

const Rgb565Image& GalleryScreen::photo() const { return photo_; }
const Rgb565Image& GalleryScreen::full_photo() const { return full_photo_; }
bool GalleryScreen::full_screen() const {
  return !lv_obj_has_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
}

// Only the picture on screen is decoded.
void GalleryScreen::refresh() {
  const bool full = lv_subject_get_int(gallery_.fullscreen_subject()) != 0;
  if (full) {
    lv_obj_remove_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
    draw(full_photo_, gallery_.photo());
  } else {
    lv_obj_add_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
    draw(photo_, gallery_.photo());
  }
}

}  // namespace view
