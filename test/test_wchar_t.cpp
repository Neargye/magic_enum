// Licensed under the MIT License <http://opensource.org/licenses/MIT>.
// SPDX-License-Identifier: MIT
// Copyright (c) 2019 - 2026 Daniil Goncharov <neargye@gmail.com>.

#include <doctest/doctest.h>

#include <string>
#include <string_view>

#define MAGIC_ENUM_USING_ALIAS_STRING_VIEW using string_view = std::wstring_view;
#define MAGIC_ENUM_USING_ALIAS_STRING      using string      = std::wstring;
#define MAGIC_ENUM_NO_STD_FORMAT
#define MAGIC_ENUM_NO_FMT_FORMAT
#include <magic_enum/magic_enum_all.hpp>

#include "test_fixed_string.hpp"
#include "test_helpers.hpp"

#include <array>
#include <cwctype>
#include <iomanip>
#include <sstream>

enum class Color { RED = -12, GREEN = 7, BLUE = 15 };
constexpr wchar_t red_name[] = {L'r', L'e', L'd'};
template <>
constexpr magic_enum::customize::customize_t magic_enum::customize::enum_name<Color>(Color value) noexcept {
  switch (value) {
    case Color::RED:
      return string_view{red_name, std::size(red_name)};
    default:
      return default_tag;
  }
}

enum class WideFlags { First = 1, Second = 2 };
template <>
struct magic_enum::customize::enum_range<WideFlags> {
  static constexpr bool is_flags = true;
};

using namespace magic_enum;
using namespace magic_enum_tests;

static_assert(is_magic_enum_supported, "magic_enum: Unsupported compiler (https://github.com/Neargye/magic_enum#compiler-compatibility).");

TEST_CASE("bool enum wide string lookup") {
  enum class Binary : bool { FALSE_VALUE = false, TRUE_VALUE = true };
  static_assert(enum_cast<Binary>(L"FALSE_VALUE") == Binary::FALSE_VALUE);
  static_assert(enum_cast<Binary>(L"TRUE_VALUE") == Binary::TRUE_VALUE);
  static_assert(!enum_cast<Binary>(L"INVALID").has_value());
  static_assert(!enum_cast<Binary>(L"").has_value());
  static_assert(!enum_contains<Binary>(L"INVALID"));
  static_assert(enum_cast<Binary>(L"false_value", case_insensitive) == Binary::FALSE_VALUE);
  const wchar_t* name = L"FALSE_VALUE";
  CHECK(enum_cast<Binary>(name) == Binary::FALSE_VALUE);
  CHECK(enum_cast<Binary>(std::wstring{name}) == Binary::FALSE_VALUE);
}

TEST_CASE("enum_cast") {
  SUBCASE("string") {
    constexpr auto cr = enum_cast<Color>(L"red");
    REQUIRE(cr.value() == Color::RED);
    REQUIRE(enum_cast<Color&>(L"GREEN").value() == Color::GREEN);
    REQUIRE(enum_cast<Color>(L"blue", [](wchar_t lhs, wchar_t rhs) { return std::towlower(static_cast<std::wint_t>(lhs)) == std::towlower(static_cast<std::wint_t>(rhs)); }).value() == Color::BLUE);
    REQUIRE_FALSE(enum_cast<Color>(L"None").has_value());
  }

  SUBCASE("integer") {
    Color cm[3] = {Color::RED, Color::GREEN, Color::BLUE};
    constexpr auto cr = enum_cast<Color>(-12);
    REQUIRE(cr.value() == Color::RED);
    REQUIRE(enum_cast<Color&>(7).value() == Color::GREEN);
    REQUIRE(enum_cast<Color>(static_cast<int>(cm[2])).value() == Color::BLUE);
    REQUIRE_FALSE(enum_cast<Color>(0).has_value());
  }
}

TEST_CASE("enum_values") {
  REQUIRE(std::is_same_v<decltype(enum_values<Color>()), const std::array<Color, 3>&>);

  constexpr auto& s1 = enum_values<Color&>();
  REQUIRE(s1 == std::array<Color, 3>{{Color::RED, Color::GREEN, Color::BLUE}});
}

TEST_CASE("enum_count") {
  constexpr auto s1 = enum_count<Color&>();
  REQUIRE(s1 == 3);
}

TEST_CASE("enum_name") {
  SUBCASE("automatic storage") {
    constexpr Color cr = Color::RED;
    constexpr auto cr_name = enum_name(cr);
    Color cm[3] = {Color::RED, Color::GREEN, Color::BLUE};
    Color cb = Color::BLUE;
    REQUIRE(cr_name == L"red");
    REQUIRE(enum_name<Color&>(cb) == L"BLUE");
    REQUIRE(enum_name<as_flags<false>>(cm[1]) == L"GREEN");
    REQUIRE(enum_name<as_common<true>>(cm[1]) == L"GREEN");
    REQUIRE(enum_name<as_flags<false>>(static_cast<Color>(0)).empty());
  }

  SUBCASE("static storage") {
    constexpr Color cr = Color::RED;
    constexpr auto cr_name = enum_name<cr>();
    constexpr Color cm[3] = {Color::RED, Color::GREEN, Color::BLUE};
    REQUIRE(cr_name == L"red");
    REQUIRE(enum_name<Color::BLUE>() == L"BLUE");
    REQUIRE(enum_name<cm[1]>() == L"GREEN");
  }
}

TEST_CASE("enum_names") {
  REQUIRE(std::is_same_v<decltype(enum_names<Color>()), const std::array<std::wstring_view, 3>&>);

  constexpr auto& s1 = enum_names<Color&>();
  REQUIRE(s1 == std::array<std::wstring_view, 3>{{L"red", L"GREEN", L"BLUE"}});
}

TEST_CASE("enum_entries") {
  REQUIRE(std::is_same_v<decltype(enum_entries<Color>()), const std::array<std::pair<Color, std::wstring_view>, 3>&>);

  constexpr auto& s1 = enum_entries<Color&>();
  REQUIRE(s1 == std::array<std::pair<Color, std::wstring_view>, 3>{{{Color::RED, L"red"}, {Color::GREEN, L"GREEN"}, {Color::BLUE, L"BLUE"}}});
}

TEST_CASE("wstring_view lifetime and null termination") {
  std::wstring_view static_name{};
  static_name = enum_name<Color::BLUE>();
  require_null_terminated(static_name, L"BLUE");

  std::wstring_view customized_name{};
  customized_name = enum_name(Color::RED);
  require_null_terminated(customized_name, L"red");

  std::wstring_view invalid_name{};
  invalid_name = enum_name(static_cast<Color>(0));
  require_null_terminated(invalid_name, L"");

  std::wstring_view type_name{};
  type_name = enum_type_name<Color>();
  require_null_terminated(type_name, L"Color");

  std::wstring_view array_name{};
  array_name = enum_names<Color>()[1];
  require_null_terminated(array_name, L"GREEN");

  std::wstring_view entry_name{};
  entry_name = enum_entries<Color>()[2].second;
  require_null_terminated(entry_name, L"BLUE");

  for (std::wstring_view name : enum_names<Color>()) {
    require_null_terminated(name);
  }
  for (const auto& entry : enum_entries<Color>()) {
    require_null_terminated(entry.second);
  }
}

TEST_CASE("ostream_operators") {
  SUBCASE("field width applies to the name") {
    using namespace magic_enum::ostream_operators;

    std::wostringstream wide;
    wide << std::setfill(L'_') << std::setw(6) << Color::RED << L'|';
    REQUIRE(wide.str() == L"___red|");

    std::ostringstream narrow;
    narrow << std::setfill('_') << std::setw(6) << Color::RED << '|';
    REQUIRE(narrow.str() == "___red|");
  }

  require_ostream(std::make_optional(Color::RED), L"red");
  require_ostream(Color::GREEN, L"GREEN");
  require_ostream(Color::BLUE, L"BLUE");
  require_ostream(static_cast<Color>(0), L"0");
  require_ostream(std::make_optional(static_cast<Color>(0)), L"0");
}

TEST_CASE("istream_operators") {
  require_istream(Color::GREEN, L"GREEN");
  require_istream(Color::BLUE, L"BLUE");
  require_istream(Color::GREEN, "GREEN");
}

TEST_CASE("wide String parameter") {
  using Name = FixedString<16, wchar_t>;
  static_assert(std::is_same_v<decltype(enum_flags_name(WideFlags::First)), std::wstring>);
  static_assert(enum_flags_name<WideFlags, Name>(static_cast<WideFlags>(3), L',') == L"First,Second");
  REQUIRE(enum_flags_name(static_cast<WideFlags>(3)) == L"First|Second");

  constexpr containers::bitset<Color> bits{Color::RED, Color::BLUE};
  static_assert(bits.to_string<Name>() == L"red|BLUE");
  static_assert(bits.to_string<Name>(containers::raw_access) == L"101");
}

TEST_CASE("containers_bitset_iostream") {
  magic_enum::containers::bitset<Color> bits {Color::RED, Color::BLUE};
  std::wstringstream output;
  output << bits;
  REQUIRE(output.str() == L"red|BLUE");

  std::wstringstream input {L"GREEN"};
  input >> bits;
  const magic_enum::containers::bitset<Color> expected {Color::GREEN};
  REQUIRE(bits == expected);
}

TEST_CASE("containers_bitset_iostream_with_narrow_stream") {
  magic_enum::containers::bitset<Color> bits {Color::RED, Color::BLUE};
  std::ostringstream output;
  output << bits;
  REQUIRE(output.str() == "red|BLUE");

  std::istringstream input {"GREEN"};
  input >> bits;
  const magic_enum::containers::bitset<Color> expected {Color::GREEN};
  REQUIRE(bits == expected);
}

TEST_CASE("containers_bitset_ostream_field_width") {
  const magic_enum::containers::bitset<Color> bits{Color::RED, Color::BLUE};
  for (const bool left : {false, true}) {
    std::wostringstream stream;
    stream.setf(left ? std::ios::left : std::ios::right, std::ios::adjustfield);
    stream.fill(L'_');
    stream.width(12);
    stream << bits;
    REQUIRE(stream.width() == 0);
    stream << L'!';
    REQUIRE(stream.str() == (left ? L"red|BLUE____!" : L"____red|BLUE!"));
  }

  std::basic_ostringstream<wchar_t, CustomCharTraits<wchar_t>> custom;
  custom.fill(L'_');
  custom.width(12);
  custom << bits << L'!';
  const auto result = custom.str();
  REQUIRE(std::wstring(result.data(), result.size()) == L"____red|BLUE!");
}
