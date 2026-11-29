// SPDX-License-Identifier: MIT
//
// The camera part of the view model: what the screen shows after each user action.
// Uses LVGL subjects, but no display.

#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <future>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "base_viewmodel.h"
#include "camera/latest_frame.h"
#include "looks/last_look.h"
#include "looks/look_library.h"
#include "lvgl.h"
#include "support/test_paths.h"

using keyringcam::looks::load_looks;
using keyringcam::looks::Look;
using viewmodel::BaseViewModel;

namespace {

void ensure_lvgl() {
  if (!lv_is_initialized()) {
    lv_init();
  }
}

std::vector<Look> builtin_looks() {
  auto library = load_looks({builtin_looks_dir()});
  REQUIRE(library.problems.empty());
  return std::move(library.looks);  // cool, faded, mono, pop, warm
}

std::string text(lv_subject_t* subject) { return lv_subject_get_string(subject); }

}  // namespace

TEST_CASE("the camera screen starts on Natural, ready") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());

  CHECK(text(vm.look_name_subject()) == "Natural");
  CHECK(text(vm.look_position_subject()) == "1/6");
  CHECK(text(vm.camera_status_subject()).empty());  // nothing to say
  CHECK(lv_subject_get_int(vm.look_index_subject()) == 0);
  CHECK(vm.current_lut() == nullptr);
}

TEST_CASE("next and previous update what the screen shows") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());

  vm.next_look();
  CHECK(text(vm.look_name_subject()) == "Cool Morning");
  CHECK(text(vm.look_position_subject()) == "2/6");
  CHECK(lv_subject_get_int(vm.look_index_subject()) == 1);
  REQUIRE(vm.current_lut() != nullptr);
  CHECK(vm.current_lut()->title == "Cool Morning");

  vm.previous_look();
  vm.previous_look();
  CHECK(text(vm.look_name_subject()) == "Warm Afternoon");
  CHECK(text(vm.look_position_subject()) == "6/6");
}

TEST_CASE("surprise switches to a real look") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());

  vm.surprise_look();

  CHECK(lv_subject_get_int(vm.look_index_subject()) != 0);
  CHECK(vm.current_lut() != nullptr);
  CHECK(text(vm.look_name_subject()) != "Natural");
  CHECK(text(vm.camera_status_subject()).empty());  // the new name says it all
}

TEST_CASE("surprise without looks says there is nothing to draw") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks({});

  vm.surprise_look();

  CHECK(text(vm.look_name_subject()) == "Natural");
  CHECK(text(vm.camera_status_subject()) == "No looks");
}

TEST_CASE("without a camera the shutter says so instead of pretending") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());

  vm.take_photo();

  CHECK(text(vm.camera_status_subject()) == "No camera");
}

TEST_CASE("a photo is taken in the background and reported when it is done") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());
  vm.next_look();  // Cool Morning
  std::promise<std::optional<std::string>> result;
  int calls                                    = 0;
  const keyringcam::looks::CubeLut* look_given = nullptr;
  vm.set_photo_handler([&](const keyringcam::looks::CubeLut* look) {
    ++calls;
    look_given = look;
    return result.get_future();
  });

  vm.take_photo();
  CHECK(text(vm.camera_status_subject()) == "…");
  REQUIRE(look_given != nullptr);
  CHECK(look_given->title == "Cool Morning");

  vm.take_photo();  // still busy: ignored
  vm.next_look();   // look locked while shooting
  vm.poll();        // not finished yet
  CHECK(calls == 1);
  CHECK(text(vm.look_name_subject()) == "Cool Morning");
  CHECK(text(vm.camera_status_subject()) == "…");

  result.set_value(std::nullopt);
  vm.poll();
  CHECK(text(vm.camera_status_subject()) == "Saved");
  vm.next_look();  // ready again
  CHECK(text(vm.look_name_subject()) == "Faded Print");
}

TEST_CASE("a failed photo shows its error") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());
  vm.set_photo_handler([](const keyringcam::looks::CubeLut*) {
    std::promise<std::optional<std::string>> failed;
    failed.set_value(std::string("Card full"));
    return failed.get_future();
  });

  vm.take_photo();
  vm.poll();

  CHECK(text(vm.camera_status_subject()) == "Card full");
}

TEST_CASE("polling without a photo in progress changes nothing") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());
  vm.poll();
  CHECK(text(vm.camera_status_subject()).empty());
}

TEST_CASE("waiting for a photo finishes it even if nobody polls") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());
  vm.set_photo_handler([](const keyringcam::looks::CubeLut*) {
    return std::async(std::launch::async, [] {
      std::this_thread::sleep_for(std::chrono::milliseconds(30));
      return std::optional<std::string>();
    });
  });

  vm.take_photo();
  CHECK(vm.photo_in_progress());
  vm.wait_for_photo();

  CHECK_FALSE(vm.photo_in_progress());
  CHECK(text(vm.camera_status_subject()) == "Saved");
}

TEST_CASE("the viewfinder source is shared with the screen") {
  ensure_lvgl();
  BaseViewModel vm;
  keyringcam::camera::LatestFrame frames;
  CHECK(vm.viewfinder() == nullptr);
  vm.set_viewfinder(&frames);
  CHECK(vm.viewfinder() == &frames);
}

namespace {

std::filesystem::path temp_look_file() {
  static int counter = 0;
  const auto stamp   = std::chrono::steady_clock::now().time_since_epoch().count();
  return std::filesystem::temp_directory_path() /
         ("keyringcam-vm-" + std::to_string(stamp) + "-" + std::to_string(counter++)) / "last_look";
}

struct LookFile {
  std::filesystem::path path = temp_look_file();
  LookFile()                 = default;
  ~LookFile() {
    std::error_code ignored;
    std::filesystem::remove_all(path.parent_path(), ignored);
  }
  LookFile(const LookFile&)            = delete;
  LookFile& operator=(const LookFile&) = delete;
};

}  // namespace

TEST_CASE("the app opens on the look that was in use last time") {
  ensure_lvgl();
  const LookFile file;
  REQUIRE(keyringcam::looks::write_last_look(file.path, "pop"));
  BaseViewModel vm;
  vm.set_last_look_file(file.path);
  vm.set_looks(builtin_looks());

  CHECK(text(vm.look_name_subject()) == "Pop");
  CHECK(text(vm.look_position_subject()) == "5/6");
}

TEST_CASE("every change of look is remembered") {
  ensure_lvgl();
  const LookFile file;
  BaseViewModel vm;
  vm.set_last_look_file(file.path);
  vm.set_looks(builtin_looks());

  vm.next_look();
  CHECK(keyringcam::looks::read_last_look(file.path) == "cool");
  vm.next_look();
  CHECK(keyringcam::looks::read_last_look(file.path) == "faded");
  vm.previous_look();
  vm.previous_look();
  CHECK(keyringcam::looks::read_last_look(file.path).empty());  // Natural

  vm.surprise_look();
  CHECK_FALSE(keyringcam::looks::read_last_look(file.path).empty());
  BaseViewModel restarted;
  restarted.set_last_look_file(file.path);
  restarted.set_looks(builtin_looks());
  CHECK(text(restarted.look_name_subject()) == text(vm.look_name_subject()));
}

TEST_CASE("a look that is gone, or no file, starts on Natural and saves nothing") {
  ensure_lvgl();
  const LookFile file;
  REQUIRE(keyringcam::looks::write_last_look(file.path, "deleted-look"));
  BaseViewModel vm;
  vm.set_last_look_file(file.path);
  vm.set_looks(builtin_looks());
  CHECK(text(vm.look_name_subject()) == "Natural");
  CHECK(keyringcam::looks::read_last_look(file.path) == "deleted-look");  // kept until a change

  BaseViewModel no_file;
  no_file.set_looks(builtin_looks());
  no_file.next_look();
  CHECK(text(no_file.look_name_subject()) == "Cool Morning");
}

TEST_CASE("the shutter sound plays once for each photo actually taken") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());
  int sounds = 0;
  vm.set_shutter_sound([&sounds] { ++sounds; });

  vm.take_photo();  // no camera: no photo, no sound
  CHECK(sounds == 0);
  vm.poll();

  std::promise<std::optional<std::string>> done;
  std::future<std::optional<std::string>> result = done.get_future();
  vm.set_photo_handler([&result](const keyringcam::looks::CubeLut*) { return std::move(result); });
  vm.take_photo();
  vm.take_photo();  // still shooting: ignored
  CHECK(sounds == 1);
  done.set_value(std::nullopt);
  vm.wait_for_photo();
}
