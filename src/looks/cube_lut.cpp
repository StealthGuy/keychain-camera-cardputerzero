// SPDX-License-Identifier: MIT

#include "looks/cube_lut.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace keyringcam::looks {
namespace {

constexpr std::string_view BLANKS = " \t\r";

std::string_view trim(std::string_view text) {
  const std::size_t first = text.find_first_not_of(BLANKS);
  if (first == std::string_view::npos) {
    return {};
  }
  const std::size_t last = text.find_last_not_of(BLANKS);
  return text.substr(first, last - first + 1);
}

std::vector<std::string_view> split_fields(std::string_view text) {
  std::vector<std::string_view> fields;
  while (!text.empty()) {
    const std::size_t start = text.find_first_not_of(BLANKS);
    if (start == std::string_view::npos) {
      break;
    }
    text.remove_prefix(start);
    const std::size_t end = text.find_first_of(BLANKS);
    fields.push_back(text.substr(0, end));
    text.remove_prefix(end == std::string_view::npos ? text.size() : end);
  }
  return fields;
}

// A keyword is an upper-case identifier such as LUT_3D_SIZE; anything else is data.
bool is_keyword(std::string_view token) {
  if (token.empty() || token.front() < 'A' || token.front() > 'Z') {
    return false;
  }
  for (const char c : token) {
    const bool valid = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    if (!valid) {
      return false;
    }
  }
  return true;
}

// Locale-independent; the whole token must be the number, and floats must be finite.
template <typename Number>
bool parse_number(std::string_view token, Number& value) {
  const char* first       = token.data();  // NOLINT(bugprone-suspicious-stringview-data-usage)
  const char* last        = first + token.size();  // from_chars takes [first, last): no NUL needed
  const auto [end, error] = std::from_chars(first, last, value);
  if (error != std::errc() || end != last) {
    return false;
  }
  if constexpr (std::is_floating_point_v<Number>) {
    return std::isfinite(value);
  }
  return true;
}

// Parses fields[first..first+2] into rgb; returns false on any malformed field.
bool parse_triplet(const std::vector<std::string_view>& fields, std::size_t first, Rgb& rgb) {
  return fields.size() == first + 3 && parse_number(fields[first], rgb.r) &&
         parse_number(fields[first + 1], rgb.g) && parse_number(fields[first + 2], rgb.b);
}

}  // namespace

std::variant<CubeLut, CubeError> parse_cube(std::string_view text) {
  CubeLut lut;
  bool has_title            = false;
  bool in_data              = false;
  std::size_t expected_rows = 0;
  int line_number           = 0;

  const auto error = [&line_number](std::string message) {
    return CubeError{line_number, std::move(message)};
  };

  while (!text.empty()) {
    ++line_number;
    const std::size_t newline   = text.find('\n');
    const std::string_view line = trim(text.substr(0, newline));
    text.remove_prefix(newline == std::string_view::npos ? text.size() : newline + 1);

    if (line.empty() || line.front() == '#') {
      continue;
    }
    const std::vector<std::string_view> fields = split_fields(line);
    const std::string_view head                = fields.front();

    if (is_keyword(head)) {
      if (in_data) {
        return error("keyword " + std::string(head) + " after the data rows");
      }
      if (head == "TITLE") {
        const std::string_view value = trim(line.substr(head.size()));
        if (has_title) {
          return error("TITLE appears more than once");
        }
        if (value.size() < 2 || value.front() != '"' || value.back() != '"') {
          return error("TITLE must be a quoted string");
        }
        lut.title = std::string(value.substr(1, value.size() - 2));
        has_title = true;
      } else if (head == "LUT_3D_SIZE") {
        if (lut.size != 0) {
          return error("LUT_3D_SIZE appears more than once");
        }
        int size = 0;
        if (fields.size() != 2 || !parse_number(fields[1], size) || size < MIN_CUBE_SIZE ||
            size > MAX_CUBE_SIZE) {
          return error("LUT_3D_SIZE must be a single integer from " +
                       std::to_string(MIN_CUBE_SIZE) + " to " + std::to_string(MAX_CUBE_SIZE));
        }
        lut.size          = size;
        const auto points = static_cast<std::size_t>(size);
        expected_rows     = points * points * points;
        lut.table.reserve(expected_rows);
      } else if (head == "LUT_1D_SIZE") {
        return error("1D LUTs are not supported, only LUT_3D_SIZE");
      } else if (head == "DOMAIN_MIN" || head == "DOMAIN_MAX") {
        const float expected = head == "DOMAIN_MIN" ? 0.0F : 1.0F;
        Rgb domain{};
        if (!parse_triplet(fields, 1, domain) || domain.r != expected || domain.g != expected ||
            domain.b != expected) {
          return error("only the default domain 0 0 0 .. 1 1 1 is supported");
        }
      }
      // Other keywords (e.g. LUT_IN_VIDEO_RANGE) carry no meaning for us: ignore them.
      continue;
    }

    if (lut.size == 0) {
      return error("data row before LUT_3D_SIZE");
    }
    in_data = true;
    if (lut.table.size() == expected_rows) {
      return error("more than " + std::to_string(expected_rows) + " data rows");
    }
    Rgb rgb{};
    if (!parse_triplet(fields, 0, rgb)) {
      return error("a data row must be three finite numbers");
    }
    lut.table.push_back(rgb);
  }

  if (lut.size == 0) {
    return CubeError{0, "missing LUT_3D_SIZE"};
  }
  if (lut.table.size() != expected_rows) {
    std::string message = "expected " + std::to_string(expected_rows) +
                          " data rows for LUT_3D_SIZE " + std::to_string(lut.size) + ", found " +
                          std::to_string(lut.table.size());
    return CubeError{0, std::move(message)};
  }
  return lut;
}

}  // namespace keyringcam::looks
