/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_viewmodel.h"
#include "looks/last_look.h"
#include "photo/album.h"

#include <algorithm>
#include <chrono>
#include <system_error>
#include <utility>

namespace viewmodel {

namespace {
// Kept short on purpose: the screen only speaks when there is something to say.
constexpr const char* kStatusReady         = "";
constexpr const char* kStatusShooting      = "…";
constexpr const char* kStatusNothingToDraw = "No looks";
constexpr const char* kStatusNoCamera      = "No camera";
constexpr const char* kStatusPhotoSaved    = "Saved";
constexpr const char* kStatusNoPhotos      = "No photos";
constexpr const char* kStatusDelete        = "Click again\nto delete";  // two lines fit beside the photo
constexpr const char* kStatusNotDeleted    = "Not deleted";

int page_to_int(model::AppPage page) {
    return static_cast<int>(page);
}

} // namespace

BaseViewModel::BaseViewModel()
    : title_subject_(model_.app_title()),
      dark_mode_subject_(model_.dark_mode()),
      current_page_subject_(page_to_int(model_.current_page())),
      quit_requested_subject_(false),
      look_name_subject_(keyringcam::ui::NATURAL_LOOK_NAME),
      look_position_subject_("1/1"),
      camera_status_subject_(kStatusReady),
      look_index_subject_(0) {}

BaseViewModel::~BaseViewModel() = default;

lv_subject_t* BaseViewModel::title_subject() {
    return title_subject_.native();
}

lv_subject_t* BaseViewModel::dark_mode_subject() {
    return dark_mode_subject_.native();
}

lv_subject_t* BaseViewModel::current_page_subject() {
    return current_page_subject_.native();
}

lv_subject_t* BaseViewModel::quit_requested_subject() {
    return quit_requested_subject_.native();
}

bool BaseViewModel::is_dark_mode() const {
    return model_.dark_mode();
}

void BaseViewModel::set_dark_mode(bool enabled) {
    model_.set_dark_mode(enabled);
    publish_all();
}

void BaseViewModel::toggle_dark_mode() {
    model_.toggle_dark_mode();
    publish_all();
}

model::AppPage BaseViewModel::current_page() const {
    return model_.current_page();
}

void BaseViewModel::request_quit() {
    quit_requested_subject_.set(true);
}

void BaseViewModel::publish_all() {
    title_subject_.set(model_.app_title());
    dark_mode_subject_.set(model_.dark_mode());
    current_page_subject_.set(page_to_int(model_.current_page()));
}

bool BaseViewModel::fullscreen() {
    return lv_subject_get_int(gallery_fullscreen_subject_.native()) != 0;
}

lv_subject_t* BaseViewModel::gallery_fullscreen_subject() {
    return gallery_fullscreen_subject_.native();
}

void BaseViewModel::set_shutter_sound(std::function<void()> play) {
    shutter_sound_ = std::move(play);
}

void BaseViewModel::set_last_look_file(std::filesystem::path file) {
    last_look_file_ = std::move(file);
}

void BaseViewModel::set_looks(std::vector<keyringcam::looks::Look> looks) {
    looks_ = std::move(looks);
    std::vector<std::string> names;
    names.reserve(looks_.size());
    for (const auto& look : looks_) {
        names.push_back(look.name);
    }
    camera_ = keyringcam::ui::CameraModel(std::move(names));
    saved_look_id_.clear();
    if (!last_look_file_.empty()) {
        const std::string id = keyringcam::looks::read_last_look(last_look_file_);
        const auto found = std::find_if(looks_.begin(), looks_.end(), [&id](const auto& look) {
            return look.id == id;
        });
        if (found != looks_.end()) {
            camera_.select_look(static_cast<std::size_t>(found - looks_.begin()) + 1);
            saved_look_id_ = id;
        }
    }
    camera_status_subject_.set(kStatusReady);
    publish_camera();
}

void BaseViewModel::set_photo_handler(PhotoHandler handler) {
    photo_handler_ = std::move(handler);
}

lv_subject_t* BaseViewModel::look_name_subject() {
    return look_name_subject_.native();
}

lv_subject_t* BaseViewModel::look_position_subject() {
    return look_position_subject_.native();
}

lv_subject_t* BaseViewModel::camera_status_subject() {
    return camera_status_subject_.native();
}

lv_subject_t* BaseViewModel::look_index_subject() {
    return look_index_subject_.native();
}

const keyringcam::looks::CubeLut* BaseViewModel::current_lut() const {
    const std::size_t index = camera_.current_look();
    return index == 0 ? nullptr : &looks_[index - 1].lut;
}

void BaseViewModel::next_look() {
    camera_.next_look();
    publish_camera();
}

void BaseViewModel::previous_look() {
    camera_.previous_look();
    publish_camera();
}

void BaseViewModel::surprise_look() {
    if (!camera_.surprise(rng_)) {
        camera_status_subject_.set(kStatusNothingToDraw);
        return;
    }
    camera_status_subject_.set(kStatusReady);
    publish_camera();
}

void BaseViewModel::take_photo() {
    if (!camera_.begin_shot()) {
        return;
    }
    if (!photo_handler_) {
        camera_.finish_shot(std::string(kStatusNoCamera));
        camera_status_subject_.set(kStatusNoCamera);
        return;
    }
    camera_status_subject_.set(kStatusShooting);
    if (shutter_sound_) {
        shutter_sound_();
    }
    pending_photo_ = photo_handler_(current_lut());
}

void BaseViewModel::poll() {
    if (!pending_photo_.valid() ||
        pending_photo_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        return;
    }
    std::optional<std::string> error = pending_photo_.get();
    camera_status_subject_.set(error ? error->c_str() : kStatusPhotoSaved);
    camera_.finish_shot(std::move(error));
}

bool BaseViewModel::photo_in_progress() const {
    return pending_photo_.valid();
}

void BaseViewModel::wait_for_photo() {
    if (pending_photo_.valid()) {
        pending_photo_.wait();
        poll();
    }
}

void BaseViewModel::set_viewfinder(keyringcam::camera::LatestFrame* frames) {
    viewfinder_ = frames;
}

keyringcam::camera::LatestFrame* BaseViewModel::viewfinder() const {
    return viewfinder_;
}

void BaseViewModel::press(NavKey key) {
    if (model_.current_page() == model::AppPage::Gallery) {
        press_in_gallery(key);
        return;
    }
    switch (key) {
        case NavKey::Mode:
            gallery_.set_photos(keyringcam::photo::list_photos(photos_folder_));
            gallery_fullscreen_subject_.set(0);
            publish_gallery();
            show_page(model::AppPage::Gallery);
            break;
        case NavKey::Left: previous_look(); break;
        case NavKey::Shutter: take_photo(); break;
        case NavKey::Right: next_look(); break;
        case NavKey::Extra: surprise_look(); break;
    }
}

// A pending delete takes one more 8 to happen, and full screen only lets 5 and 7 through;
// any other key just cancels them.
void BaseViewModel::press_in_gallery(NavKey key) {
    const bool confirming = std::exchange(confirm_delete_, false);
    const bool moving = key == NavKey::Left || key == NavKey::Right;
    if ((confirming && key != NavKey::Extra) || (fullscreen() && !moving)) {
        gallery_fullscreen_subject_.set(0);
        publish_gallery();
        return;
    }
    switch (key) {
        case NavKey::Mode: show_page(model::AppPage::Camera); return;
        case NavKey::Shutter: gallery_fullscreen_subject_.set(gallery_.empty() ? 0 : 1); break;
        case NavKey::Left: gallery_.newer(); break;
        case NavKey::Right: gallery_.older(); break;
        case NavKey::Extra:
            if (confirming) {
                delete_current_photo();
                return;
            }
            confirm_delete_ = !gallery_.empty();
            break;
    }
    publish_gallery();
}

void BaseViewModel::delete_current_photo() {
    std::error_code error;
    std::filesystem::remove(gallery_.current(), error);
    if (error) {
        gallery_position_subject_.set(kStatusNotDeleted);
        return;
    }
    gallery_.remove_current();
    publish_gallery();
}

void BaseViewModel::back() {
    if (model_.current_page() != model::AppPage::Gallery) {
        return;
    }
    if (std::exchange(confirm_delete_, false) || fullscreen()) {
        gallery_fullscreen_subject_.set(0);
        publish_gallery();
        return;
    }
    show_page(model::AppPage::Camera);
}

void BaseViewModel::show_page(model::AppPage page) {
    model_.set_current_page(page);
    publish_all();
}

void BaseViewModel::publish_gallery() {
    if (confirm_delete_) {
        gallery_position_subject_.set(kStatusDelete);
        return;
    }
    gallery_position_subject_.set(gallery_.empty() ? kStatusNoPhotos : gallery_.position().c_str());
}

void BaseViewModel::set_photos_folder(std::filesystem::path folder) {
    photos_folder_ = std::move(folder);
}

lv_subject_t* BaseViewModel::gallery_position_subject() {
    return gallery_position_subject_.native();
}

const std::filesystem::path* BaseViewModel::gallery_photo() const {
    return gallery_.empty() ? nullptr : &gallery_.current();
}

void BaseViewModel::publish_camera() {
    look_name_subject_.set(camera_.current_look_name().c_str());
    const std::string position =
        std::to_string(camera_.current_look() + 1) + "/" + std::to_string(camera_.look_count());
    look_position_subject_.set(position.c_str());
    look_index_subject_.set(static_cast<int32_t>(camera_.current_look()));
    remember_look();
}

// Saves the look in use when it changes. A remembered look that is gone (Natural is shown
// instead) stays in the file until the user picks another look.
void BaseViewModel::remember_look() {
    const std::size_t index = camera_.current_look();
    std::string id = index == 0 ? std::string() : looks_[index - 1].id;
    if (last_look_file_.empty() || id == saved_look_id_) {
        return;
    }
    keyringcam::looks::write_last_look(last_look_file_, id);  // if it fails, only the memory is lost
    saved_look_id_ = std::move(id);
}

} // namespace viewmodel
