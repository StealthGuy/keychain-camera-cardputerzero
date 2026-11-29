// SPDX-License-Identifier: MIT

#include "platform/key_input.h"

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <string>

#include "logger/logger.h"

namespace platform {
namespace {

constexpr std::uint32_t POLL_MS = 10;

constexpr std::array<std::uint16_t, 8> APP_KEYS =
    {KEY_ESC, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_HELP, KEY_SYSRQ};

// The kernel's bitmap of the keys a device has: bit k of the bitmap is key code k.
bool has_app_keys(int fd) {
  std::array<std::uint8_t, KEY_MAX / 8 + 1> bits{};
  if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits.data()) < 0) {
    return false;
  }
  return std::any_of(APP_KEYS.begin(), APP_KEYS.end(), [&bits](std::uint16_t key) {
    return ((static_cast<unsigned>(bits[key / 8U]) >> (key % 8U)) & 1U) != 0;
  });
}

}  // namespace

std::optional<std::uint32_t> code_for_evdev(std::uint16_t evdev_code) {
  switch (evdev_code) {
    case KEY_ESC:
      return LV_KEY_ESC;
    case KEY_4:
      return '4';
    case KEY_5:
      return '5';
    case KEY_6:
      return '6';
    case KEY_7:
      return '7';
    case KEY_8:
      return '8';
    case KEY_HELP:
      return HELP_KEY;
    case KEY_SYSRQ:
      return SCREENSHOT_KEY;
    default:
      return std::nullopt;
  }
}

KeyInput::KeyInput(KeyListener listener)
    : listener_(std::move(listener)) {
  DIR* dir = opendir("/dev/input");
  if (dir == nullptr) {
    logger::warn("no /dev/input: {}", std::strerror(errno));
    return;
  }
  while (const dirent* entry = readdir(dir)) {
    if (std::strncmp(entry->d_name, "event", 5) != 0) {
      continue;
    }
    const std::string path = std::string("/dev/input/") + entry->d_name;
    const int fd           = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd >= 0 && has_app_keys(fd)) {
      logger::info("keyboard: {}", path);
      fds_.push_back(fd);
    } else if (fd >= 0) {
      close(fd);
    }
  }
  closedir(dir);
  timer_ = lv_timer_create(
      [](lv_timer_t* timer) { static_cast<KeyInput*>(lv_timer_get_user_data(timer))->read_(); },
      POLL_MS,
      this);
}

KeyInput::~KeyInput() {
  if (timer_ != nullptr) {
    lv_timer_delete(timer_);
  }
  for (const int fd : fds_) {
    close(fd);
  }
}

std::size_t KeyInput::keyboards() const { return fds_.size(); }

// Auto-repeat (value 2) is left out: holding a key is detected by time, not by repeats.
void KeyInput::read_() {
  input_event event{};
  for (const int fd : fds_) {
    while (read(fd, &event, sizeof(event)) == static_cast<ssize_t>(sizeof(event))) {
      if (event.type != EV_KEY || event.value == 2) {
        continue;
      }
      if (const auto code = code_for_evdev(event.code)) {
        listener_(*code, event.value == 1);
      }
    }
  }
}

}  // namespace platform
