/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <cstdint>
#include <vector>

namespace screen {

// The only screen: the viewfinder with the current look on the left, the look's name on
// the right. Without a camera (the desktop simulator) the viewfinder shows a generated
// scene labelled SIMULATION.
class CameraScreen : public BaseScreen {
public:
    CameraScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);
    ~CameraScreen() override;

private:
    void build_content(lv_obj_t* content) override;
    void use_current_look();
    void render();
    void tick();  // about 30 times a second: live frames and finished photos
    static void look_changed_cb(lv_observer_t* observer, lv_subject_t* subject);

    std::vector<uint16_t> scene_;    // RGB565: the test scene or the latest camera frame
    std::vector<uint16_t> table_;    // preview table of the current look; empty for Natural
    std::vector<uint16_t> preview_;  // scene_ with the look applied, shown on screen
    keyringcam::camera::Frame frame_;
    lv_image_dsc_t preview_dsc_{};
    lv_obj_t* viewfinder_{nullptr};
    lv_obj_t* simulation_{nullptr};
    lv_timer_t* timer_{nullptr};
};

} // namespace screen
