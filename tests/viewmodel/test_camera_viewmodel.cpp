// SPDX-License-Identifier: MIT
//
// The camera part of the view model: what the screen shows after each user action.
// Uses LVGL subjects, but no display.

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

#include "base_viewmodel.h"
#include "looks/look_library.h"
#include "lvgl.h"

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
  auto library = load_looks({KEYRINGCAM_SOURCE_DIR "/assets/looks"});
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
  CHECK(text(vm.camera_status_subject()) == "Ready");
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
  CHECK(text(vm.camera_status_subject()) == "Surprise!");
}

TEST_CASE("surprise without looks says there is nothing to draw") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks({});

  vm.surprise_look();

  CHECK(text(vm.look_name_subject()) == "Natural");
  CHECK(text(vm.camera_status_subject()) == "No looks to draw");
}

TEST_CASE("without a camera the shutter says so instead of pretending") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());

  vm.take_photo();

  CHECK(text(vm.camera_status_subject()) == "No camera available");
}

TEST_CASE("the shutter reports what the photo handler returns") {
  ensure_lvgl();
  BaseViewModel vm;
  vm.set_looks(builtin_looks());

  vm.set_photo_handler([] { return std::optional<std::string>("Card full"); });
  vm.take_photo();
  CHECK(text(vm.camera_status_subject()) == "Card full");

  vm.set_photo_handler([] { return std::optional<std::string>(); });
  vm.take_photo();
  CHECK(text(vm.camera_status_subject()) == "Photo saved");

  vm.next_look();  // a ready camera can still change look after shooting
  CHECK(text(vm.look_name_subject()) == "Cool Morning");
}
