// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

class State;

class Sprite
{
public:
    Sprite();

    byte read_byte(word address) const;
    void write_byte(word address, byte value);

    int get_y() const;
    int get_x() const;

    byte get_tile() const;

    bool priority    () const;
    bool y_flip      () const;
    bool x_flip      () const;
    bool dmg_palette () const;
    int color_vram   () const;
    int color_palette() const;

    void save_state(State &state);
    void load_state(State &state);

private:
    byte y, x;
    byte tile;
    byte flags;
};
