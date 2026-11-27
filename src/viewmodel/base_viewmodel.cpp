/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_viewmodel.h"

namespace viewmodel {

namespace {
constexpr const char* kStatusReady          = "Ready";
constexpr const char* kStatusSurprise       = "Surprise!";
constexpr const char* kStatusNothingToDraw  = "No looks to draw";
constexpr const char* kStatusNoCamera       = "No camera available";
constexpr const char* kStatusPhotoSaved     = "Photo saved";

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

void BaseViewModel::set_looks(std::vector<keyringcam::looks::Look> looks) {
    looks_ = std::move(looks);
    std::vector<std::string> names;
    names.reserve(looks_.size());
    for (const auto& look : looks_) {
        names.push_back(look.name);
    }
    camera_ = keyringcam::ui::CameraModel(std::move(names));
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
    camera_status_subject_.set(kStatusSurprise);
    publish_camera();
}

void BaseViewModel::take_photo() {
    if (!camera_.begin_shot()) {
        return;
    }
    std::optional<std::string> error =
        photo_handler_ ? photo_handler_() : std::optional<std::string>(kStatusNoCamera);
    camera_status_subject_.set(error ? error->c_str() : kStatusPhotoSaved);
    camera_.finish_shot(std::move(error));
}

void BaseViewModel::publish_camera() {
    look_name_subject_.set(camera_.current_look_name().c_str());
    const std::string position =
        std::to_string(camera_.current_look() + 1) + "/" + std::to_string(camera_.look_count());
    look_position_subject_.set(position.c_str());
    look_index_subject_.set(static_cast<int32_t>(camera_.current_look()));
}

} // namespace viewmodel
