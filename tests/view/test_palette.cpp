// SPDX-License-Identifier: MIT
//
// Guards the readability of the app palette: body text must reach WCAG AA contrast
// (4.5:1) on every surface it is drawn on, in light and dark mode.

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <set>

#include "view/ui_const.h"

namespace {

double channel_luminance(std::uint32_t channel) {
  const double c = static_cast<double>(channel) / 255.0;
  return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double relative_luminance(std::uint32_t rgb) {
  return 0.2126 * channel_luminance((rgb >> 16U) & 0xFFU) +
         0.7152 * channel_luminance((rgb >> 8U) & 0xFFU) + 0.0722 * channel_luminance(rgb & 0xFFU);
}

double contrast(std::uint32_t a, std::uint32_t b) {
  const double la = relative_luminance(a);
  const double lb = relative_luminance(b);
  return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

constexpr double WCAG_AA_TEXT = 4.5;

}  // namespace

TEST_CASE("the contrast formula matches known WCAG values") {
  CHECK(contrast(0x000000, 0xFFFFFF) == doctest::Approx(21.0));
  CHECK(contrast(0x777777, 0xFFFFFF) == doctest::Approx(4.48).epsilon(0.01));
}

TEST_CASE("light mode text is readable on every surface") {
  using namespace view::color::light;
  for (const std::uint32_t surface : {kBody, kCard, kAction, kButton}) {
    CAPTURE(surface);
    CHECK(contrast(kTextPrimary, surface) >= WCAG_AA_TEXT);
  }
}

TEST_CASE("dark mode text is readable on every surface") {
  using namespace view::color::dark;
  for (const std::uint32_t surface : {kBody, kCard, kAction, kButton}) {
    CAPTURE(surface);
    CHECK(contrast(kTextPrimary, surface) >= WCAG_AA_TEXT);
  }
}

TEST_CASE("the rainbow ribbon has five distinct colours in Keyring Cam order") {
  const std::set<std::uint32_t> distinct(std::begin(view::color::kRibbon),
                                         std::end(view::color::kRibbon));
  CHECK(distinct.size() == 5);
  CHECK(view::color::kRibbon[0] == 0xE63B2EU);  // aka, red first
  CHECK(view::color::kRibbon[4] == 0x2C7FB8U);  // ao, blue last
}
