// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"
#include "common/color.hpp"

class State;

class ColorPalette
{
public:
    ColorPalette();

    byte get_index() const;
    void set_index(byte index);

    byte get_palette() const;
    void set_palette(byte value);

    void save_state(State &state);
    void load_state(State &state);

    const Color *operator [] (int i) const;

private:
    byte index;
    bool auto_increment;

    Color palettes[8][4];
};
