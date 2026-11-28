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
#include <future>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "camera/latest_frame.h"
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
    // Starts taking a photo with `look` (nullptr for Natural) and returns its outcome: an
    // error message, or nothing once the photo is saved.
    using PhotoResult  = std::future<std::optional<std::string>>;
    using PhotoHandler = std::function<PhotoResult(const keyringcam::looks::CubeLut* look)>;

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
    void poll();  // call regularly from the UI thread to finish a photo
    bool photo_in_progress() const;
    void wait_for_photo();  // blocks until a photo in progress is finished
    void set_viewfinder(keyringcam::camera::LatestFrame* frames);  // nullptr: no live image
    keyringcam::camera::LatestFrame* viewfinder() const;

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
    PhotoResult pending_photo_;
    keyringcam::camera::LatestFrame* viewfinder_ = nullptr;
    std::mt19937 rng_{std::random_device{}()};
    reactive::StringSubject<48> look_name_subject_;
    reactive::StringSubject<16> look_position_subject_;
    reactive::StringSubject<64> camera_status_subject_;
    reactive::IntSubject look_index_subject_;
};

} // namespace viewmodel
