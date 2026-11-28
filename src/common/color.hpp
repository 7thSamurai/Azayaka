// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

class Color
{
public:
    Color();
    Color(std::uint8_t r0, std::uint8_t g0, std::uint8_t b0, std::uint8_t a0 = 0xFF);

    std::uint8_t &operator [] (std::size_t i);
    std::uint8_t  operator [] (std::size_t i) const;

    bool operator == (const Color &c) const;
    bool operator != (const Color &c) const;

    std::uint8_t r, g, b, a;
};
