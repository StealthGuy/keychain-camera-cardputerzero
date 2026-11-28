/*
 * SPDX-License-Identifier: MIT
 */

#include "camera_link.h"

#include "logger.h"

#if !USE_DESKTOP
#include "camera/libcamera_backend.h"
#include "photo/photo.h"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <future>
#endif

namespace app {

#if !USE_DESKTOP
namespace {

constexpr std::chrono::seconds kStillTimeout{5};

std::filesystem::path photo_folder() {
    const char* home = std::getenv("HOME");
    return std::filesystem::path(home && home[0] == '/' ? home : "/tmp") / "Pictures" / "KeyringCam";
}

} // namespace
#endif

CameraLink::CameraLink(viewmodel::BaseViewModel& view_model) : view_model_(view_model) {
#if !USE_DESKTOP
    using keyringcam::camera::Frame;
    session_ = std::make_unique<keyringcam::camera::CameraSession>(keyringcam::camera::make_libcamera_backend(),
                                                                   keyringcam::camera::DEFAULT_CONFIG);
    if (auto error = session_->start([this](const Frame& frame) { frames_.put(frame); })) {
        LOG_WARN("camera unavailable: {}", *error);
        session_.reset();
        return;
    }
    view_model_.set_viewfinder(&frames_);
    view_model_.set_photo_handler([this](const keyringcam::looks::CubeLut* look) {
        return std::async(std::launch::async, [this, look]() -> std::optional<std::string> {
            const keyringcam::camera::StillResult still = session_->capture_still(kStillTimeout);
            if (const auto* error = std::get_if<std::string>(&still)) {
                LOG_WARN("photo failed: {}", *error);
                return std::string("Camera error");
            }
            const std::time_t now = std::time(nullptr);
            std::tm local{};
            localtime_r(&now, &local);
            const auto saved = keyringcam::photo::save_photo(std::get<Frame>(still), look, photo_folder(), local);
            if (const auto* error = std::get_if<std::string>(&saved)) {
                LOG_WARN("photo not saved: {}", *error);
                return std::string("Not saved");
            }
            LOG_INFO("photo saved: {}", std::get<std::filesystem::path>(saved).string());
            return std::nullopt;
        });
    });
#endif
}

CameraLink::~CameraLink() {
    view_model_.wait_for_photo();
    view_model_.set_photo_handler({});
    view_model_.set_viewfinder(nullptr);
    session_.reset(); // stops the camera: no frame arrives after this
}

} // namespace app
