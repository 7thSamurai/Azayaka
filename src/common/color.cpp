// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/color.hpp"
#include <cassert>

Color::Color() : r(0x00), g(0x00), b(0x00), a(0xFF) {
}

Color::Color(std::uint8_t r0, std::uint8_t g0, std::uint8_t b0, std::uint8_t a0) : r(r0), g(g0), b(b0), a(a0) {
}

std::uint8_t &Color::operator [] (std::size_t i) {
    assert(i < 4);

    return reinterpret_cast<std::uint8_t*>(this)[i];
}

std::uint8_t Color::operator [] (std::size_t i) const {
    assert(i < 4);

    return reinterpret_cast<const std::uint8_t*>(this)[i];
}

bool Color::operator == (const Color &c) const {
    return r == c.r && g == c.g && b == c.b && a == c.a;
}

bool Color::operator != (const Color &c) const {
    return r != c.r || g != c.g || b != c.b || a != c.a;
}
