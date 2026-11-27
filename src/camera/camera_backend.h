// SPDX-License-Identifier: MIT
//
// The boundary between Keyring Cam and a camera implementation: libcamera on the
// CardputerZero, a fake in tests.

#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace keyringcam::camera {

struct Size {
  int width;
  int height;
};

struct CameraConfig {
  Size preview;
  Size still;
};

// The only configuration Keyring Cam uses: a small viewfinder and full-field 2 MP stills
// (the IMX219 2x2 binned mode), set up once so the camera never needs new buffers later.
constexpr CameraConfig DEFAULT_CONFIG{{320, 240}, {1640, 1232}};

struct Frame {
  Size size;
  std::vector<std::uint8_t> bytes;  // stills are YUV 4:2:0 planar (I420)
};

// A captured frame, or the reason there is none.
using StillResult = std::variant<Frame, std::string>;

class CameraBackend {
 public:
  using StillCallback = std::function<void(StillResult)>;

  virtual ~CameraBackend() = default;

  // Opens the camera and allocates every buffer it will need. Returns an error message on
  // failure. Called at most once.
  virtual std::optional<std::string> configure(const CameraConfig& config) = 0;

  // Starts streaming. Returns an error message on failure.
  virtual std::optional<std::string> start() = 0;

  // Asks for one still. On success `done` is called exactly once, possibly on another
  // thread, unless stop() runs first. Returns an error message if the request is refused.
  virtual std::optional<std::string> request_still(StillCallback done) = 0;

  // Stops the camera and releases everything. Safe in any state. Once it returns, no
  // callback is running or will run.
  virtual void stop() noexcept = 0;
};

}  // namespace keyringcam::camera
