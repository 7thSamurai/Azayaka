// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

class State;

class TileAttribute
{
public:
    TileAttribute();

    byte read_byte() const;
    void write_byte(byte value);

    int pal_num  () const; // Palette number
    int vbank    () const; // VRAM bank
    bool x_flip  () const; // Horizontal flip
    bool y_flip  () const; // Vertical flip
    bool priority() const; // BG to OAM priority

    void save_state(State &state);
    void load_state(State &state);

private:
    byte value;
};
