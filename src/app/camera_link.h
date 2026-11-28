/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_viewmodel.h"
#include "camera/camera_session.h"
#include "camera/latest_frame.h"

#include <memory>

namespace app {

// On the CardputerZero: runs the camera, feeds the viewfinder and saves photos to
// ~/Pictures/KeyringCam. On the desktop there is no camera and it does nothing.
// Destroy it before the view model; it finishes a photo in progress first.
class CameraLink {
public:
    explicit CameraLink(viewmodel::BaseViewModel& view_model);
    ~CameraLink();

    CameraLink(const CameraLink&) = delete;
    CameraLink& operator=(const CameraLink&) = delete;

private:
    viewmodel::BaseViewModel& view_model_;
    keyringcam::camera::LatestFrame frames_;
    std::unique_ptr<keyringcam::camera::CameraSession> session_;
};

} // namespace app
