// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"
#include "common/color.hpp"

class State;

class DmgPalette
{
public:
    DmgPalette();

    byte get_palette() const;
    void set_palette(byte palette);

    const Color operator [] (int i) const;

    void save_state(State &state);
    void load_state(State &state);

private:
    byte palette;

    Color colors[4];
};
