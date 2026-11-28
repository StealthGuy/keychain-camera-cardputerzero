/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <cstdint>
#include <vector>

namespace screen {

// The photos taken so far, newest first: the photo where the viewfinder is, its position
// ("2/12") beside it.
class GalleryScreen : public BaseScreen {
public:
    GalleryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

private:
    void build_content(lv_obj_t* content) override;
    void show_current();
    static void position_changed_cb(lv_observer_t* observer, lv_subject_t* subject);

    std::vector<uint16_t> pixels_;  // RGB565, the size of the viewfinder
    lv_image_dsc_t dsc_{};
    lv_obj_t* image_{nullptr};
};

} // namespace screen
