/*
 * SPDX-License-Identifier: MIT
 */

#include "camera_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "looks/colour.h"
#include "looks/preview_table.h"
#include "theme.h"
#include "src/misc/cache/instance/lv_image_cache.h"

#include <cmath>
#include <cstring>

namespace screen {
namespace {

constexpr int kViewfinderWidth  = 144;  // 4:3, like the photos
constexpr int kViewfinderHeight = 108;
constexpr int kPanelX           = 156;

// A simple, colourful landscape: sky, sun, two hills and a field. Enough colours to show
// what a look does, drawn in code so no image file is needed.
std::vector<uint16_t> make_test_scene(int width, int height) {
    using keyringcam::looks::rgb_to_rgb565;
    std::vector<uint16_t> pixels(static_cast<size_t>(width * height));
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const float fx = static_cast<float>(x) / static_cast<float>(width);
            const float fy = static_cast<float>(y) / static_cast<float>(height);
            keyringcam::looks::Rgb colour{0.35F + 0.4F * fy, 0.6F + 0.3F * fy, 0.95F};  // sky
            const float aspect = static_cast<float>(width) / static_cast<float>(height);
            const float sun    = std::hypot((fx - 0.72F) * aspect, fy - 0.28F);
            if (sun < 0.12F) {
                colour = {1.0F, 0.85F, 0.35F};
            }
            if (fy > 0.62F - 0.12F * std::sin(fx * 5.0F)) {
                colour = {0.25F, 0.55F + 0.2F * fy, 0.3F};  // hills
            }
            if (fy > 0.82F) {
                colour = {0.75F, 0.5F, 0.3F};  // field
            }
            pixels[static_cast<size_t>(y * width + x)] = rgb_to_rgb565(colour);
        }
    }
    return pixels;
}

lv_obj_t* make_label(lv_obj_t* parent,
                     const lv_font_t* font,
                     lv_subject_t* text,
                     lv_subject_t* dark_mode,
                     int y) {
    auto* label = lv_label_create(parent);
    if (text) {
        lv_label_bind_text(label, text, nullptr);
    }
    lv_obj_set_width(label, view::kScreenWidth - kPanelX - 6);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_pos(label, kPanelX, y);
    reactive::bind_theme(label, dark_mode, reactive::ThemeRole::Text);
    return label;
}

} // namespace

CameraScreen::CameraScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets),
      scene_(make_test_scene(kViewfinderWidth, kViewfinderHeight)),
      preview_(scene_) {
    init();
    timer_ = lv_timer_create([](lv_timer_t* timer) { static_cast<CameraScreen*>(lv_timer_get_user_data(timer))->tick(); },
                             33,
                             this);
}

CameraScreen::~CameraScreen() {
    if (timer_) {
        lv_timer_delete(timer_);
    }
}

void CameraScreen::build_content(lv_obj_t* content) {
    preview_dsc_.header.magic  = LV_IMAGE_HEADER_MAGIC;
    preview_dsc_.header.cf     = LV_COLOR_FORMAT_RGB565;
    preview_dsc_.header.w      = kViewfinderWidth;
    preview_dsc_.header.h      = kViewfinderHeight;
    preview_dsc_.header.stride = kViewfinderWidth * 2;
    preview_dsc_.data_size     = static_cast<uint32_t>(preview_.size() * sizeof(uint16_t));
    preview_dsc_.data          = reinterpret_cast<const uint8_t*>(preview_.data());

    viewfinder_ = lv_image_create(content);
    lv_image_set_src(viewfinder_, &preview_dsc_);
    lv_obj_set_pos(viewfinder_, 4, 1);

    // Without a camera, say plainly that this is not a real image. Hidden at the first frame.
    simulation_ = lv_label_create(viewfinder_);
    lv_label_set_text(simulation_, "SIMULATION");
    const lv_font_t* tiny = assets().load_standard_font(10);
    lv_obj_set_style_text_font(simulation_, tiny ? tiny : &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_color(simulation_, lv_color_hex(0xf5efe3), 0);
    lv_obj_set_style_bg_color(simulation_, lv_color_hex(0x1e1c1a), 0);
    lv_obj_set_style_bg_opa(simulation_, LV_OPA_70, 0);
    lv_obj_set_style_pad_hor(simulation_, 3, 0);
    lv_obj_align(simulation_, LV_ALIGN_BOTTOM_LEFT, 2, -2);

    auto* dark_mode  = view_model().dark_mode_subject();
    const auto* name = assets().load_standard_font(18);
    const auto* body = assets().load_standard_font(13, app::StandardFontWeight::Regular);
    make_label(content, name ? name : &lv_font_montserrat_18, view_model().look_name_subject(), dark_mode, 14);
    make_label(content, body ? body : &lv_font_montserrat_12, view_model().look_position_subject(), dark_mode, 40);
    make_label(content, body ? body : &lv_font_montserrat_12, view_model().camera_status_subject(), dark_mode, 84);

    lv_subject_add_observer_obj(view_model().look_index_subject(), look_changed_cb, viewfinder_, this);
}

void CameraScreen::use_current_look() {
    const keyringcam::looks::CubeLut* lut = view_model().current_lut();
    table_ = lut ? keyringcam::looks::build_preview_table(*lut) : std::vector<uint16_t>{};
    render();
}

void CameraScreen::render() {
    for (size_t i = 0; i < scene_.size(); ++i) {
        preview_[i] = table_.empty() ? scene_[i] : table_[scene_[i]];
    }
    lv_image_cache_drop(&preview_dsc_);
    lv_obj_invalidate(viewfinder_);
}

void CameraScreen::tick() {
    view_model().poll();
    keyringcam::camera::LatestFrame* frames = view_model().viewfinder();
    if (!frames || !frames->take(frame_) || frame_.size.width != kViewfinderWidth ||
        frame_.size.height != kViewfinderHeight || frame_.bytes.size() != scene_.size() * 2) {
        return;
    }
    std::memcpy(scene_.data(), frame_.bytes.data(), frame_.bytes.size());
    lv_obj_add_flag(simulation_, LV_OBJ_FLAG_HIDDEN);
    render();
}

void CameraScreen::look_changed_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* screen = static_cast<CameraScreen*>(lv_observer_get_user_data(observer));
    if (screen) {
        screen->use_current_look();
    }
}

} // namespace screen
