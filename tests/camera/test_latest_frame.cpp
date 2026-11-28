// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <chrono>
#include <cstdint>
#include <thread>

#include "camera/latest_frame.h"

using keyringcam::camera::Frame;
using keyringcam::camera::LatestFrame;

namespace {

constexpr int FRAMES = 2000;

Frame frame_with(std::uint8_t value) { return Frame{{1, 1}, {value, value}}; }

}  // namespace

TEST_CASE("there is nothing to take before the first frame") {
  LatestFrame latest;
  Frame out;
  CHECK_FALSE(latest.take(out));
}

TEST_CASE("a frame is taken once") {
  LatestFrame latest;
  latest.put(frame_with(7));
  Frame out;

  REQUIRE(latest.take(out));
  CHECK(out.bytes[0] == 7);
  CHECK(out.size.width == 1);
  CHECK_FALSE(latest.take(out));
}

TEST_CASE("only the newest frame is kept") {
  LatestFrame latest;
  latest.put(frame_with(1));
  latest.put(frame_with(2));
  Frame out;

  REQUIRE(latest.take(out));
  CHECK(out.bytes[0] == 2);
  CHECK_FALSE(latest.take(out));
}

TEST_CASE("frames from another thread arrive in order and the last one is not lost") {
  LatestFrame latest;
  std::thread camera([&latest] {
    for (int i = 0; i < FRAMES; ++i) {
      latest.put(frame_with(static_cast<std::uint8_t>(i % 256)));
    }
  });

  Frame out;
  int taken           = 0;
  int previous        = -1;
  bool ordered        = true;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (taken < FRAMES && std::chrono::steady_clock::now() < deadline) {
    if (latest.take(out)) {
      const int value = out.bytes[0];
      ordered         = ordered && (value > previous || previous - value > 128);  // allow wrap
      previous        = value;
      ++taken;
    }
    if (out.bytes.size() == 2 && out.bytes[0] == static_cast<std::uint8_t>((FRAMES - 1) % 256)) {
      break;
    }
    std::this_thread::yield();
  }
  camera.join();

  CHECK(ordered);
  REQUIRE(out.bytes.size() == 2);
  CHECK(out.bytes[0] == static_cast<std::uint8_t>((FRAMES - 1) % 256));
}
