// SPDX-License-Identifier: MIT
//
// Raw key events from the CardputerZero's keyboard (Linux evdev), as LVGL key codes.

#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "lvgl.h"

namespace platform {

// The keyboard's Fn layer sends these for Fn+H and Fn+J.
constexpr std::uint32_t HELP_KEY       = 0x200013U;
constexpr std::uint32_t SCREENSHOT_KEY = 0x200012U;

using KeyListener = std::function<void(std::uint32_t code, bool pressed)>;

// The key code for an evdev key, if the app uses that key: '4' to '8', LV_KEY_ESC,
// HELP_KEY or SCREENSHOT_KEY.
std::optional<std::uint32_t> code_for_evdev(std::uint16_t evdev_code);

// Opens every keyboard under /dev/input that has the app's keys and reads it from an LVGL
// timer. Stops when the returned object is destroyed.
class KeyInput {
 public:
  explicit KeyInput(KeyListener listener);
  ~KeyInput();
  KeyInput(const KeyInput&)            = delete;
  KeyInput& operator=(const KeyInput&) = delete;

  std::size_t keyboards() const;

 private:
  void read_();

  KeyListener listener_;
  std::vector<int> fds_;
  lv_timer_t* timer_ = nullptr;
};

}  // namespace platform
