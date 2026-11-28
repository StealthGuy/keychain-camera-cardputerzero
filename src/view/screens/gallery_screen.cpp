/*
 * SPDX-License-Identifier: MIT
 */

#include "gallery_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "photo/album.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include "ui/viewfinder.h"

#include <algorithm>
#include <variant>

namespace screen {
namespace {

constexpr int kPhotoWidth   = 144;  // same place and size as the viewfinder
constexpr int kPhotoHeight  = 108;
constexpr uint16_t kNoPhoto = 0x18e3;  // sumi ink in RGB565

} // namespace

GalleryScreen::GalleryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets), pixels_(kPhotoWidth * kPhotoHeight, kNoPhoto) {
    init();
}

void GalleryScreen::build_content(lv_obj_t* content) {
    dsc_.header.magic  = LV_IMAGE_HEADER_MAGIC;
    dsc_.header.cf     = LV_COLOR_FORMAT_RGB565;
    dsc_.header.w      = kPhotoWidth;
    dsc_.header.h      = kPhotoHeight;
    dsc_.header.stride = kPhotoWidth * 2;
    dsc_.data_size     = static_cast<uint32_t>(pixels_.size() * sizeof(uint16_t));
    dsc_.data          = reinterpret_cast<const uint8_t*>(pixels_.data());
    image_             = lv_image_create(content);
    lv_image_set_src(image_, &dsc_);
    lv_obj_set_pos(image_, 4, 1);

    auto* position  = lv_label_create(content);
    const auto* big = assets().load_standard_font(18);
    lv_obj_set_style_text_font(position, big ? big : &lv_font_montserrat_18, 0);
    lv_obj_set_pos(position, 156, 14);
    lv_label_bind_text(position, view_model().gallery_position_subject(), nullptr);
    reactive::bind_theme(position, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    lv_subject_add_observer_obj(view_model().gallery_position_subject(), position_changed_cb, image_, this);
}

void GalleryScreen::show_current() {
    std::fill(pixels_.begin(), pixels_.end(), kNoPhoto);
    if (const auto* path = view_model().gallery_photo()) {
        const auto preview = keyringcam::photo::read_preview(*path, kPhotoWidth, kPhotoHeight);
        if (const auto* frame = std::get_if<keyringcam::camera::Frame>(&preview)) {
            keyringcam::ui::fit_frame(*frame, kPhotoWidth, kPhotoHeight, pixels_);
        }
    }
    lv_image_cache_drop(&dsc_);
    lv_obj_invalidate(image_);
}

void GalleryScreen::position_changed_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    static_cast<GalleryScreen*>(lv_observer_get_user_data(observer))->show_current();
}

} // namespace screen
