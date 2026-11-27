/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <cstdint>
#include <vector>

namespace screen {

// The only screen: a viewfinder on the left, the current look on the right.
// Until the live camera stream exists (roadmap step 6c) the viewfinder shows a generated
// test scene, labelled SIMULATION, with the selected look applied.
class CameraScreen : public BaseScreen {
public:
    CameraScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

private:
    void build_content(lv_obj_t* content) override;
    void refresh_viewfinder();
    static void look_changed_cb(lv_observer_t* observer, lv_subject_t* subject);

    std::vector<uint16_t> scene_;    // RGB565 test scene
    std::vector<uint16_t> preview_;  // scene_ with the current look applied
    lv_image_dsc_t preview_dsc_{};
    lv_obj_t* viewfinder_{nullptr};
};

} // namespace screen
