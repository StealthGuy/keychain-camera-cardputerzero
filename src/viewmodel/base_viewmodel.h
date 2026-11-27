/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "subjects.h"
#include "base_model.h"

#include "lvgl.h"

#include <functional>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "looks/look_library.h"
#include "ui/camera_model.h"

namespace viewmodel {

class BaseViewModel {
public:
    BaseViewModel();
    ~BaseViewModel();

    BaseViewModel(const BaseViewModel&) = delete;
    BaseViewModel& operator=(const BaseViewModel&) = delete;

    lv_subject_t* title_subject();
    lv_subject_t* dark_mode_subject();
    lv_subject_t* current_page_subject();
    lv_subject_t* quit_requested_subject();

    bool is_dark_mode() const;
    void set_dark_mode(bool enabled);
    void toggle_dark_mode();

    model::AppPage current_page() const;
    void request_quit();

    // Camera screen
    // Takes a photo; returns an error message, or nothing when the photo was saved.
    using PhotoHandler = std::function<std::optional<std::string>()>;

    void set_looks(std::vector<keyringcam::looks::Look> looks);
    void set_photo_handler(PhotoHandler handler);
    lv_subject_t* look_name_subject();
    lv_subject_t* look_position_subject();
    lv_subject_t* camera_status_subject();
    lv_subject_t* look_index_subject();
    const keyringcam::looks::CubeLut* current_lut() const;  // nullptr for Natural
    void next_look();
    void previous_look();
    void surprise_look();
    void take_photo();

private:
    void publish_all();
    void publish_camera();

    model::BaseModel model_;
    reactive::StringSubject<32> title_subject_;
    reactive::BoolSubject dark_mode_subject_;
    reactive::IntSubject current_page_subject_;
    reactive::BoolSubject quit_requested_subject_;

    std::vector<keyringcam::looks::Look> looks_;
    keyringcam::ui::CameraModel camera_{{}};
    PhotoHandler photo_handler_;
    std::mt19937 rng_{std::random_device{}()};
    reactive::StringSubject<48> look_name_subject_;
    reactive::StringSubject<16> look_position_subject_;
    reactive::StringSubject<64> camera_status_subject_;
    reactive::IntSubject look_index_subject_;
};

} // namespace viewmodel
