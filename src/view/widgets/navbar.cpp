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

struct Action {
    const char* icon;
    lv_event_cb_t on_click;
};

// Order matches the keys 4, 5, 6, 7, 8.
const std::array<Action, 5> kActions = {{
    {ICON_SIGN_OUT, [](lv_event_t* e) { view_model_of(e).request_quit(); }},
    {ICON_CARET_LEFT, [](lv_event_t* e) { view_model_of(e).previous_look(); }},
    {ICON_CAMERA, [](lv_event_t* e) { view_model_of(e).take_photo(); }},
    {ICON_CARET_RIGHT, [](lv_event_t* e) { view_model_of(e).next_look(); }},
    {ICON_SPARKLE, [](lv_event_t* e) { view_model_of(e).surprise_look(); }},
}};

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
                                                        kActions[i].icon,
                                                        icon_font ? icon_font : &lv_font_montserrat_14,
                                                        view::palette(false).text,
                                                        view::palette(true).text,
                                                        kActions[i].on_click,
                                                        &view_model_,
                                                        true);
        icon_buttons_[i]->build();
        lv_obj_set_style_translate_x(icon_buttons_[i]->root(), kNavButtonXOffsets[i], 0);
        platform::register_nav_button(i, icon_buttons_[i]->root());
    }
}

} // namespace view::widgets
