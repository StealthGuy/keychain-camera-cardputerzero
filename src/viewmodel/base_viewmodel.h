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
#include "ui/gallery.h"

#include <filesystem>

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

    // Where the look in use is remembered between runs. Call before set_looks, which goes
    // back to the remembered look; every change of look is then saved there.
    void set_last_look_file(std::filesystem::path file);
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
    // Played when a photo is taken (the shutter key was accepted and there is a camera).
    void set_shutter_sound(std::function<void()> play);

    // The five keys 4 to 8 under the screen, and a short ESC.
    // Camera:  gallery, previous look, shutter, next look, surprise; ESC does nothing.
    // Gallery: camera, newer photo, full screen, older photo, delete (8 again to confirm);
    //          ESC goes back to the camera. In full screen or while a delete waits, any key
    //          but 5/7 (or 8 to confirm) and ESC just cancel.
    enum class NavKey { Mode, Left, Shutter, Right, Extra };
    void press(NavKey key);
    void back();

    void set_photos_folder(std::filesystem::path folder);
    lv_subject_t* gallery_position_subject();
    lv_subject_t* gallery_fullscreen_subject();  // 1 while the photo fills the screen
    const std::filesystem::path* gallery_photo() const;  // nullptr when there is none
    keyringcam::camera::LatestFrame* viewfinder() const;

private:
    void publish_all();
    void publish_camera();
    void remember_look();
    void publish_gallery();
    void press_in_gallery(NavKey key);
    bool fullscreen();
    void delete_current_photo();
    void show_page(model::AppPage page);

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
    keyringcam::ui::Gallery gallery_;
    std::filesystem::path last_look_file_;
    std::string saved_look_id_;  // the look id in last_look_file_, as far as we know
    std::filesystem::path photos_folder_;
    reactive::StringSubject<32> gallery_position_subject_;
    reactive::IntSubject gallery_fullscreen_subject_;
    std::function<void()> shutter_sound_;
    bool confirm_delete_ = false;  // the next 8 in the gallery deletes the photo
    std::mt19937 rng_{std::random_device{}()};
    reactive::StringSubject<48> look_name_subject_;
    reactive::StringSubject<16> look_position_subject_;
    reactive::StringSubject<64> camera_status_subject_;
    reactive::IntSubject look_index_subject_;
};

} // namespace viewmodel
