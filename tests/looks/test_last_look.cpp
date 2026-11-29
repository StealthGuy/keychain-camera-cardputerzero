// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "looks/last_look.h"

namespace fs = std::filesystem;
using keyringcam::looks::read_last_look;
using keyringcam::looks::write_last_look;

namespace {

class TempDir {
 public:
  TempDir() {
    static std::atomic<int> counter{0};
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    path_ = fs::temp_directory_path() /
            ("keyringcam-last-" + std::to_string(stamp) + "-" + std::to_string(counter++));
    fs::create_directories(path_);
  }
  ~TempDir() {
    std::error_code ignored;
    fs::remove_all(path_, ignored);
  }
  TempDir(const TempDir&)            = delete;
  TempDir& operator=(const TempDir&) = delete;
  const fs::path& path() const { return path_; }

 private:
  fs::path path_;
};

}  // namespace

TEST_CASE("the last look is read back after it is written") {
  const TempDir dir;
  const fs::path file = dir.path() / "new folder" / "last_look";

  REQUIRE(write_last_look(file, "warm"));
  CHECK(read_last_look(file) == "warm");
  REQUIRE(write_last_look(file, ""));  // Natural
  CHECK(read_last_look(file).empty());
}

TEST_CASE("a missing file means Natural") {
  const TempDir dir;
  CHECK(read_last_look(dir.path() / "last_look").empty());
}

TEST_CASE("a hand-edited file is read without spaces or extra lines") {
  const TempDir dir;
  std::ofstream(dir.path() / "last_look") << "  pop \r\nsomething else\n";
  CHECK(read_last_look(dir.path() / "last_look") == "pop");
}

TEST_CASE("a file that cannot be written says so") {
  const TempDir dir;
  CHECK_FALSE(write_last_look(dir.path(), "warm"));  // a folder, not a file
}
