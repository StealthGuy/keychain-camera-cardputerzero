// SPDX-License-Identifier: MIT
//
// The five keys and ESC on the camera and in the gallery.

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <optional>
#include <string>

#include "base_viewmodel.h"
#include "lvgl.h"

namespace fs = std::filesystem;
using model::AppPage;
using viewmodel::BaseViewModel;
using Key = viewmodel::BaseViewModel::NavKey;

namespace {

void ensure_lvgl() {
  if (!lv_is_initialized()) {
    lv_init();
  }
}

std::string text(lv_subject_t* subject) { return lv_subject_get_string(subject); }

constexpr const char* CONFIRM_DELETE = "Click again\nto delete";

class PhotoFolder {
 public:
  explicit PhotoFolder(int photos) {
    static std::atomic<int> counter{0};
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    path_ = fs::temp_directory_path() /
            ("keyringcam-gallery-" + std::to_string(stamp) + "-" + std::to_string(counter++));
    fs::create_directories(path_);
    for (int i = 1; i <= photos; ++i) {
      std::ofstream(path_ / ("KC_2026112" + std::to_string(i) + "_120000.jpg")) << "x";
    }
  }
  ~PhotoFolder() {
    std::error_code ignored;
    fs::remove_all(path_, ignored);
  }
  PhotoFolder(const PhotoFolder&)            = delete;
  PhotoFolder& operator=(const PhotoFolder&) = delete;
  const fs::path& path() const { return path_; }

 private:
  fs::path path_;
};

}  // namespace

TEST_CASE("key 4 opens the gallery on the newest photo") {
  ensure_lvgl();
  const PhotoFolder folder(3);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());

  vm.press(Key::Mode);

  CHECK(vm.current_page() == AppPage::Gallery);
  CHECK(text(vm.gallery_position_subject()) == "1/3");
  REQUIRE(vm.gallery_photo() != nullptr);
  CHECK(vm.gallery_photo()->filename() == "KC_20261123_120000.jpg");
}

TEST_CASE("in the gallery 5 and 7 move between photos") {
  ensure_lvgl();
  const PhotoFolder folder(3);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);

  vm.press(Key::Right);
  CHECK(text(vm.gallery_position_subject()) == "2/3");
  vm.press(Key::Right);
  vm.press(Key::Right);  // stops at the oldest
  CHECK(text(vm.gallery_position_subject()) == "3/3");
  vm.press(Key::Left);
  CHECK(text(vm.gallery_position_subject()) == "2/3");
}

TEST_CASE("an empty gallery says so") {
  ensure_lvgl();
  const PhotoFolder folder(0);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());

  vm.press(Key::Mode);

  CHECK(vm.current_page() == AppPage::Gallery);
  CHECK(text(vm.gallery_position_subject()) == "No photos");
  CHECK(vm.gallery_photo() == nullptr);
}

TEST_CASE("key 4 and ESC go back to the camera, and no key takes a photo") {
  ensure_lvgl();
  const PhotoFolder folder(1);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  int photos_taken = 0;
  vm.set_photo_handler([&photos_taken](const keyringcam::looks::CubeLut*) {
    ++photos_taken;
    std::promise<std::optional<std::string>> done;
    done.set_value(std::nullopt);
    return done.get_future();
  });

  vm.press(Key::Mode);
  REQUIRE(vm.current_page() == AppPage::Gallery);
  for (const Key key :
       {Key::Left, Key::Shutter, Key::Shutter, Key::Right, Key::Extra, Key::Extra}) {
    vm.press(key);
  }
  vm.press(Key::Mode);
  CHECK(vm.current_page() == AppPage::Camera);
  vm.press(Key::Mode);
  vm.back();
  CHECK(vm.current_page() == AppPage::Camera);
  CHECK(photos_taken == 0);
}

TEST_CASE("on the camera the keys change looks and take photos, and ESC does nothing") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks({});
  int photos_taken = 0;
  vm.set_photo_handler([&photos_taken](const keyringcam::looks::CubeLut*) {
    ++photos_taken;
    std::promise<std::optional<std::string>> done;
    done.set_value(std::nullopt);
    return done.get_future();
  });

  vm.press(Key::Shutter);
  vm.poll();
  vm.press(Key::Extra);  // no looks: says so
  vm.back();

  CHECK(photos_taken == 1);
  CHECK(text(vm.camera_status_subject()) == "No looks");
  CHECK(vm.current_page() == AppPage::Camera);
}

TEST_CASE("in the gallery 8 asks, and 8 again deletes the photo") {
  ensure_lvgl();
  const PhotoFolder folder(2);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);
  REQUIRE(vm.gallery_photo() != nullptr);
  const fs::path newest = *vm.gallery_photo();

  vm.press(Key::Extra);
  CHECK(text(vm.gallery_position_subject()) == CONFIRM_DELETE);
  CHECK(fs::exists(newest));

  vm.press(Key::Extra);
  CHECK_FALSE(fs::exists(newest));
  CHECK(text(vm.gallery_position_subject()) == "1/1");
  REQUIRE(vm.gallery_photo() != nullptr);
  CHECK(vm.gallery_photo()->filename() == "KC_20261121_120000.jpg");

  vm.press(Key::Extra);
  vm.press(Key::Extra);
  CHECK(text(vm.gallery_position_subject()) == "No photos");
  CHECK(fs::is_empty(folder.path()));
  CHECK(vm.current_page() == AppPage::Gallery);
}

TEST_CASE("any other key or ESC cancels a delete, and does nothing else") {
  ensure_lvgl();
  const PhotoFolder folder(2);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);

  for (const Key key : {Key::Left, Key::Right, Key::Shutter, Key::Mode}) {
    vm.press(Key::Extra);
    vm.press(key);
    CHECK(text(vm.gallery_position_subject()) == "1/2");
    CHECK(vm.current_page() == AppPage::Gallery);
  }
  vm.press(Key::Extra);
  vm.back();
  CHECK(text(vm.gallery_position_subject()) == "1/2");
  CHECK(vm.current_page() == AppPage::Gallery);

  vm.press(Key::Extra);  // asking again starts over
  CHECK(text(vm.gallery_position_subject()) == CONFIRM_DELETE);
  vm.press(Key::Right);
  CHECK(std::distance(fs::directory_iterator(folder.path()), fs::directory_iterator{}) == 2);
}

TEST_CASE("leaving the gallery forgets a pending delete") {
  ensure_lvgl();
  const PhotoFolder folder(1);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);
  vm.press(Key::Extra);
  vm.press(Key::Mode);  // cancels
  vm.press(Key::Mode);  // back to the camera
  REQUIRE(vm.current_page() == AppPage::Camera);
  vm.press(Key::Mode);
  vm.press(Key::Extra);  // asks, it does not delete
  CHECK(text(vm.gallery_position_subject()) == CONFIRM_DELETE);
  CHECK_FALSE(fs::is_empty(folder.path()));
}

TEST_CASE("an empty gallery has nothing to delete") {
  ensure_lvgl();
  const PhotoFolder folder(0);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);

  vm.press(Key::Extra);
  CHECK(text(vm.gallery_position_subject()) == "No photos");
  vm.press(Key::Extra);
  CHECK(text(vm.gallery_position_subject()) == "No photos");
}

namespace {

bool fullscreen(BaseViewModel& vm) {
  return lv_subject_get_int(vm.gallery_fullscreen_subject()) != 0;
}

}  // namespace

TEST_CASE("in the gallery 6 shows the photo full screen") {
  ensure_lvgl();
  const PhotoFolder folder(3);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);
  REQUIRE_FALSE(fullscreen(vm));

  vm.press(Key::Shutter);
  CHECK(fullscreen(vm));
  CHECK(vm.current_page() == AppPage::Gallery);

  vm.press(Key::Right);  // 5 and 7 still move between photos
  CHECK(fullscreen(vm));
  CHECK(text(vm.gallery_position_subject()) == "2/3");
  vm.press(Key::Left);
  CHECK(text(vm.gallery_position_subject()) == "1/3");
}

TEST_CASE("any other key or ESC leaves full screen, and does nothing else") {
  ensure_lvgl();
  const PhotoFolder folder(2);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);

  for (const Key key : {Key::Shutter, Key::Mode, Key::Extra}) {
    vm.press(Key::Shutter);
    REQUIRE(fullscreen(vm));
    vm.press(key);
    CHECK_FALSE(fullscreen(vm));
    CHECK(vm.current_page() == AppPage::Gallery);
    CHECK(text(vm.gallery_position_subject()) == "1/2");  // no delete was asked
  }
  vm.press(Key::Shutter);
  vm.back();
  CHECK_FALSE(fullscreen(vm));
  CHECK(vm.current_page() == AppPage::Gallery);
}

TEST_CASE("there is nothing to show full screen in an empty gallery") {
  ensure_lvgl();
  const PhotoFolder folder(0);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);
  vm.press(Key::Shutter);
  CHECK_FALSE(fullscreen(vm));
}

TEST_CASE("6 during a pending delete only cancels it") {
  ensure_lvgl();
  const PhotoFolder folder(1);
  BaseViewModel vm;
  vm.set_photos_folder(folder.path());
  vm.press(Key::Mode);
  vm.press(Key::Extra);
  vm.press(Key::Shutter);
  CHECK_FALSE(fullscreen(vm));
  CHECK(text(vm.gallery_position_subject()) == "1/1");
}
