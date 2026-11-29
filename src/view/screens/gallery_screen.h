/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <cstdint>
#include <vector>

namespace screen {

// The photos taken so far, newest first: the photo where the viewfinder is, its position
// ("2/12") beside it, or the whole photo over the full screen.
class GalleryScreen : public BaseScreen {
public:
    GalleryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

private:
    // An RGB565 image the screen draws from its own pixel buffer.
    struct Picture {
        Picture(int width, int height);
        void attach(lv_obj_t* parent);
        void show(const std::filesystem::path* photo);  // nullptr: blank

        int width;
        int height;
        std::vector<uint16_t> pixels;
        lv_image_dsc_t dsc{};
        lv_obj_t* image{nullptr};
    };

    void build_content(lv_obj_t* content) override;
    void show_current();
    static void changed_cb(lv_observer_t* observer, lv_subject_t* subject);

    Picture small_;
    Picture full_;
    lv_obj_t* full_screen_{nullptr};
};

} // namespace screen
