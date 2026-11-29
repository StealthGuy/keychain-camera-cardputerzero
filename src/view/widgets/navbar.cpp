/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "navbar.h"

#include "asset_manager.h"
#include "bindings.h"
#include "linux_input.h"
#include "theme.h"
#include "ui_const.h"

namespace view::widgets {
namespace {

viewmodel::BaseViewModel& view_model_of(lv_event_t* event) {
    return *static_cast<viewmodel::BaseViewModel*>(lv_event_get_user_data(event));
}

using Key = viewmodel::BaseViewModel::NavKey;

// Keys 4 to 8, left to right. The view model decides what each key does on each page.
const std::array<lv_event_cb_t, 5> kPress = {{
    [](lv_event_t* e) { view_model_of(e).press(Key::Mode); },
    [](lv_event_t* e) { view_model_of(e).press(Key::Left); },
    [](lv_event_t* e) { view_model_of(e).press(Key::Shutter); },
    [](lv_event_t* e) { view_model_of(e).press(Key::Right); },
    [](lv_event_t* e) { view_model_of(e).press(Key::Extra); },
}};

// What the keys show; an empty icon still works but is not drawn.
constexpr std::array<const char*, 5> kCameraIcons  = {ICON_IMAGES, ICON_CARET_LEFT, ICON_CAMERA, ICON_CARET_RIGHT, ICON_SPARKLE};
constexpr std::array<const char*, 5> kGalleryIcons = {ICON_CAMERA, ICON_CARET_LEFT, ICON_FULL_SCREEN, ICON_CARET_RIGHT, ICON_TRASH};

constexpr std::array<int32_t, 5> kNavButtonXOffsets = {30, 17, 2, -15, -30};

} // namespace

NavBar::NavBar(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets) {}

NavBar::~NavBar() {
    for (size_t i = 0; i < icon_buttons_.size(); ++i) {
        if (icon_buttons_[i]) {
            platform::unregister_nav_button(i, icon_buttons_[i]->root());
        }
    }
}

void NavBar::build() {
    if (core_obj_) {
        return;
    }

    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), kNavBarHeight);
    lv_obj_align(core_obj_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(core_obj_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(core_obj_, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_left(core_obj_, 8, 0);
    lv_obj_set_style_pad_right(core_obj_, 8, 0);
    reactive::bind_theme(core_obj_, view_model_.dark_mode_subject(), reactive::ThemeRole::Bar);

    const lv_font_t* icon_font = assets_.load_font("Phosphor-Fill.ttf", 22);
    for (size_t i = 0; i < icon_buttons_.size(); ++i) {
        icon_buttons_[i] = std::make_unique<IconButton>(core_obj_,
                                                        view_model_,
                                                        32,
                                                        24,
                                                        kCameraIcons[i],
                                                        icon_font ? icon_font : &lv_font_montserrat_14,
                                                        view::palette(false).text,
                                                        view::palette(true).text,
                                                        kPress[i],
                                                        &view_model_,
                                                        true);
        icon_buttons_[i]->build();
        lv_obj_set_style_translate_x(icon_buttons_[i]->root(), kNavButtonXOffsets[i], 0);
        platform::register_nav_button(i, icon_buttons_[i]->root());
    }
    reactive::observe_obj(core_obj_, view_model_.current_page_subject(), page_changed_cb, this);
}

void NavBar::page_changed_cb(lv_observer_t* observer, lv_subject_t* subject) {
    auto* bar = static_cast<NavBar*>(lv_observer_get_user_data(observer));
    const bool gallery = lv_subject_get_int(subject) == static_cast<int>(model::AppPage::Gallery);
    for (size_t i = 0; i < bar->icon_buttons_.size(); ++i) {
        bar->icon_buttons_[i]->set_text(gallery ? kGalleryIcons[i] : kCameraIcons[i]);
    }
}

} // namespace view::widgets
