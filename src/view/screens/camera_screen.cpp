// SPDX-License-Identifier: MIT

#include "view/screens/camera_screen.h"

#include "looks/preview_table.h"
#include "platform/assets.h"
#include "ui/test_scene.h"
#include "ui/viewfinder.h"
#include "view/theme.h"

namespace view {
namespace {

constexpr int PANEL_X = 156;

void make_label(lv_obj_t* parent,
                const lv_font_t* font,
                lv_subject_t* text,
                lv_subject_t* dark_mode,
                int y) {
  lv_obj_t* label = lv_label_create(parent);
  lv_label_bind_text(label, text, nullptr);
  lv_obj_set_width(label, SCREEN_WIDTH - PANEL_X - 6);
  lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_pos(label, PANEL_X, y);
  bind_theme(label, dark_mode, Role::TEXT);
}

}  // namespace

CameraScreen::CameraScreen(viewmodel::AppViewModel& app, platform::Assets& assets)
    : PageScreen(app, assets),
      camera_(app.camera()),
      scene_(keyringcam::ui::make_test_scene(VIEWFINDER_WIDTH, VIEWFINDER_HEIGHT)),
      viewfinder_(content(), VIEWFINDER_WIDTH, VIEWFINDER_HEIGHT),
      simulation_(lv_label_create(viewfinder_.obj())) {
  lv_obj_set_pos(viewfinder_.obj(), 4, 1);

  // Say plainly that this is not a real image, until the first camera frame arrives.
  lv_label_set_text(simulation_, "SIMULATION");
  lv_obj_set_style_text_font(simulation_, assets.text_font(10), 0);
  lv_obj_set_style_text_color(simulation_, rgb(color::LIGHT.background), 0);  // washi on sumi
  lv_obj_set_style_bg_color(simulation_, rgb(color::DARK.background), 0);
  lv_obj_set_style_bg_opa(simulation_, LV_OPA_70, 0);
  lv_obj_set_style_pad_hor(simulation_, 3, 0);
  lv_obj_align(simulation_, LV_ALIGN_BOTTOM_LEFT, 2, -2);

  lv_subject_t* dark_mode = app.dark_mode_subject();
  const lv_font_t* body   = assets.text_font(13, platform::Weight::REGULAR);
  make_label(content(), assets.text_font(18), camera_.look_name_subject(), dark_mode, 14);
  make_label(content(), body, camera_.look_position_subject(), dark_mode, 40);
  make_label(content(), body, camera_.status_subject(), dark_mode, 84);

  lv_subject_add_observer_obj(
      camera_.look_index_subject(),
      [](lv_observer_t* observer, lv_subject_t*) {
        static_cast<CameraScreen*>(lv_observer_get_user_data(observer))->use_look_();
      },
      viewfinder_.obj(),
      this);
  timer_ = lv_timer_create(
      [](lv_timer_t* timer) { static_cast<CameraScreen*>(lv_timer_get_user_data(timer))->tick(); },
      TICK_MS,
      this);
}

CameraScreen::~CameraScreen() { lv_timer_delete(timer_); }

const Rgb565Image& CameraScreen::viewfinder() const { return viewfinder_; }

bool CameraScreen::simulated() const { return !lv_obj_has_flag(simulation_, LV_OBJ_FLAG_HIDDEN); }

void CameraScreen::tick() {
  camera_.poll();
  keyringcam::camera::LatestFrame* frames = camera_.viewfinder();
  if (frames == nullptr || !frames->take(frame_) ||
      !keyringcam::ui::fit_frame(frame_, VIEWFINDER_WIDTH, VIEWFINDER_HEIGHT, scene_)) {
    return;
  }
  lv_obj_add_flag(simulation_, LV_OBJ_FLAG_HIDDEN);
  render_();
}

// A look's preview table turns each RGB565 pixel into its looked-at colour in one step.
void CameraScreen::use_look_() {
  const keyringcam::looks::CubeLut* lut = camera_.current_lut();
  table_ =
      lut != nullptr ? keyringcam::looks::build_preview_table(*lut) : std::vector<std::uint16_t>{};
  render_();
}

void CameraScreen::render_() {
  std::vector<std::uint16_t>& pixels = viewfinder_.pixels();
  for (std::size_t i = 0; i < scene_.size(); ++i) {
    pixels[i] = table_.empty() ? scene_[i] : table_[scene_[i]];
  }
  viewfinder_.refresh();
}

}  // namespace view
