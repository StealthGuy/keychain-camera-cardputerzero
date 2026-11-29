// SPDX-License-Identifier: MIT
//
// The camera page: the viewfinder with the current look on the left; the look's name, its
// position and what the camera has to say on the right. Without a camera the viewfinder
// shows a test scene labelled SIMULATION.

#pragma once

#include <cstdint>
#include <vector>

#include "camera/camera_backend.h"
#include "view/screens/page_screen.h"
#include "view/widgets/rgb565_image.h"

namespace view {

class CameraScreen : public PageScreen {
 public:
  static constexpr int VIEWFINDER_WIDTH  = 144;  // 4:3, like the photos
  static constexpr int VIEWFINDER_HEIGHT = 108;
  static constexpr std::uint32_t TICK_MS = 33;  // about 30 frames a second

  CameraScreen(viewmodel::AppViewModel& app, platform::Assets& assets);
  ~CameraScreen() override;

  void tick();  // takes a new camera frame and finishes a photo; runs every TICK_MS
  const Rgb565Image& viewfinder() const;
  bool simulated() const;  // still showing the test scene

 private:
  void use_look_();
  void render_();

  viewmodel::CameraViewModel& camera_;
  std::vector<std::uint16_t> scene_;  // the test scene or the latest camera frame
  std::vector<std::uint16_t> table_;  // the current look's preview table; empty for Natural
  keyringcam::camera::Frame frame_;
  Rgb565Image viewfinder_;
  lv_obj_t* simulation_;
  lv_timer_t* timer_;
};

}  // namespace view
