/*
 * SPDX-License-Identifier: MIT
 */

#include "gallery_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "photo/album.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include "ui/viewfinder.h"
#include "theme.h"

#include <algorithm>
#include <variant>

namespace screen {
namespace {

constexpr uint16_t kBlank = 0x0000;  // black, like the full-screen frame around the photo

} // namespace

GalleryScreen::Picture::Picture(int width, int height)
    : width(width), height(height), pixels(static_cast<size_t>(width) * height, kBlank) {}

void GalleryScreen::Picture::attach(lv_obj_t* parent) {
    dsc.header.magic  = LV_IMAGE_HEADER_MAGIC;
    dsc.header.cf     = LV_COLOR_FORMAT_RGB565;
    dsc.header.w      = width;
    dsc.header.h      = height;
    dsc.header.stride = width * 2;
    dsc.data_size     = static_cast<uint32_t>(pixels.size() * sizeof(uint16_t));
    dsc.data          = reinterpret_cast<const uint8_t*>(pixels.data());
    image             = lv_image_create(parent);
    lv_image_set_src(image, &dsc);
}

// Decodes at the smallest JPEG scale that still covers the picture, so it stays quick.
void GalleryScreen::Picture::show(const std::filesystem::path* photo) {
    std::fill(pixels.begin(), pixels.end(), kBlank);
    if (photo != nullptr) {
        const auto preview = keyringcam::photo::read_preview(*photo, width, height);
        if (const auto* frame = std::get_if<keyringcam::camera::Frame>(&preview)) {
            keyringcam::ui::fit_frame(*frame, width, height, pixels);
        }
    }
    lv_image_cache_drop(&dsc);
    lv_obj_invalidate(image);
}

GalleryScreen::GalleryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets),
      small_(144, 108),                      // same place and size as the viewfinder
      full_(view::kScreenHeight * 4 / 3, view::kScreenHeight) {  // the whole 4:3 photo
    init();
}

void GalleryScreen::build_content(lv_obj_t* content) {
    small_.attach(content);
    lv_obj_set_pos(small_.image, 4, 1);

    auto* position  = lv_label_create(content);
    const auto* big = assets().load_standard_font(18);
    lv_obj_set_style_text_font(position, big ? big : &lv_font_montserrat_18, 0);
    lv_obj_set_pos(position, 156, 14);
    lv_label_bind_text(position, view_model().gallery_position_subject(), nullptr);
    reactive::bind_theme(position, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    // Created last on the screen root, so it covers the title and key bars too.
    full_screen_ = lv_obj_create(lv_obj_get_parent(content));
    lv_obj_remove_style_all(full_screen_);
    lv_obj_set_size(full_screen_, view::kScreenWidth, view::kScreenHeight);
    lv_obj_set_style_bg_color(full_screen_, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(full_screen_, LV_OPA_COVER, 0);
    lv_obj_add_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
    full_.attach(full_screen_);
    lv_obj_center(full_.image);

    lv_subject_add_observer_obj(view_model().gallery_position_subject(), changed_cb, full_screen_, this);
    lv_subject_add_observer_obj(view_model().gallery_fullscreen_subject(), changed_cb, full_screen_, this);
}

void GalleryScreen::show_current() {
    const bool full = lv_subject_get_int(view_model().gallery_fullscreen_subject()) != 0;
    if (full) {
        lv_obj_remove_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
        full_.show(view_model().gallery_photo());
    }
    else {
        lv_obj_add_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
        small_.show(view_model().gallery_photo());
    }
}

void GalleryScreen::changed_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    static_cast<GalleryScreen*>(lv_observer_get_user_data(observer))->show_current();
}

} // namespace screen
