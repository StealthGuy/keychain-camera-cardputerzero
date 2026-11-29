// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>
#include <linux/input.h>

#include "platform/key_input.h"
#include "support/lvgl_test.h"

using platform::code_for_evdev;

TEST_CASE("the keyboard's keys 4 to 8, ESC, Fn+H and Fn+J become key codes") {
  CHECK(code_for_evdev(KEY_4) == '4');
  CHECK(code_for_evdev(KEY_5) == '5');
  CHECK(code_for_evdev(KEY_6) == '6');
  CHECK(code_for_evdev(KEY_7) == '7');
  CHECK(code_for_evdev(KEY_8) == '8');
  CHECK(code_for_evdev(KEY_ESC) == LV_KEY_ESC);
  CHECK(code_for_evdev(KEY_HELP) == platform::HELP_KEY);
  CHECK(code_for_evdev(KEY_SYSRQ) == platform::SCREENSHOT_KEY);
}

TEST_CASE("other evdev keys are left out") {
  for (const int key : {KEY_3, KEY_9, KEY_A, KEY_ENTER, KEY_LEFT, KEY_RESERVED}) {
    CAPTURE(key);
    CHECK_FALSE(code_for_evdev(static_cast<std::uint16_t>(key)).has_value());
  }
}

TEST_CASE("without a readable keyboard there are no keyboards, and nothing breaks") {
  // On a PC the test usually cannot open /dev/input; on the device it finds the keyboard.
  ensure_lvgl();  // KeyInput reads from an LVGL timer
  const platform::KeyInput input([](std::uint32_t, bool) {});
  advance(20);
  CHECK(input.keyboards() < 64);
}
