/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */



#pragma once

#include <cstdint>

namespace view {

// some font constants
constexpr const char* ICON_SIGN_OUT           = "\uE42A";
constexpr const char* ICON_TEXT_BOLD          = "\uE5BE";
constexpr const char* ICON_MOON               = "\uE330";
constexpr const char* ICON_SUN                = "\uE474";
constexpr const char* ICON_SQUARE_ARROW_LEFT  = "\uE074";
constexpr const char* ICON_SQUARE_ARROW_RIGHT = "\uE076";
constexpr const char* ICON_CAMERA             = "\uE10E";
constexpr const char* ICON_IMAGES             = "\uE836";
constexpr const char* ICON_TRASH              = "\uE4A6";
constexpr const char* ICON_FULL_SCREEN        = "\uE1D0";
constexpr const char* ICON_CARET_LEFT         = "\uE138";
constexpr const char* ICON_CARET_RIGHT        = "\uE13A";
constexpr const char* ICON_SPARKLE            = "\uE6A2";
constexpr const char* ICON_MINUS              = "\uE32A";
constexpr const char* ICON_PLUS               = "\uE3D4";
constexpr const char* ICON_INFO               = "\uE2CE";
constexpr const char* ICON_WIFI_NONE          = "\uE4F0";
constexpr const char* ICON_WIFI_LOW           = "\uE4EC";
constexpr const char* ICON_WIFI_MEDIUM        = "\uE4EE";
constexpr const char* ICON_WIFI_HIGH          = "\uE4EA";
constexpr const char* ICON_ETHERNET           = "\uEDDE";
constexpr const char* ICON_BAT_FULL           = "\uE7C4";
constexpr const char* ICON_BAT_HIGH           = "\uE7C2";
constexpr const char* ICON_BAT_MEDIUM         = "\uE7C0";
constexpr const char* ICON_BAT_LOW            = "\uE7BE";
constexpr const char* ICON_BAT_EMPTY          = "\uE7C6";
constexpr const char* ICON_BAT_CHARGING       = "\uE0BC";

namespace color {

// Keyring Cam palette (docs/design.md): washi paper, sumi ink and a rainbow ribbon.
// Text contrast is guarded by tests/view/test_palette.cpp.

// The five ribbon stripes, top to bottom: aka, daidai, kiiro, midori, ao.
constexpr uint32_t kRibbon[5] = {0xe63b2e, 0xf39237, 0xf7c844, 0x43a35b, 0x2c7fb8};

namespace light {
constexpr uint32_t kPrimary      = 0xe63b2e;  // aka: shutter and selection
constexpr uint32_t kInfo         = 0x2c7fb8;  // ao
constexpr uint32_t kSuccess      = 0x43a35b;  // midori
constexpr uint32_t kWarning      = 0xf39237;  // daidai
constexpr uint32_t kError        = 0xb3261e;  // deep aka, readable on paper
constexpr uint32_t kBody         = 0xf5efe3;  // washi
constexpr uint32_t kCard         = 0xebe3d3;
constexpr uint32_t kAction       = 0xe6dcc8;  // bars
constexpr uint32_t kButton       = 0xebe3d3;
constexpr uint32_t kBorder       = 0xd6ccb8;
constexpr uint32_t kTextPrimary  = 0x1e1c1a;  // sumi
constexpr uint32_t kTextDisabled = 0xa89f90;
} // namespace light

namespace dark {
constexpr uint32_t kPrimary      = 0xe63b2e;  // aka
constexpr uint32_t kInfo         = 0x7fb6e0;
constexpr uint32_t kSuccess      = 0x5dbb73;
constexpr uint32_t kWarning      = 0xf39237;
constexpr uint32_t kError        = 0xff6b5e;
constexpr uint32_t kBody         = 0x1e1c1a;  // sumi
constexpr uint32_t kCard         = 0x2a2724;
constexpr uint32_t kAction       = 0x121110;  // bars
constexpr uint32_t kButton       = 0x2a2724;
constexpr uint32_t kBorder       = 0x4a4640;
constexpr uint32_t kTextPrimary  = 0xece6da;  // washi-tinted text
constexpr uint32_t kTextDisabled = 0x8f887c;
} // namespace dark

} // namespace color

} // namespace view
