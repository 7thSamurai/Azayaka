// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"

class State;

class Lcdc : public Component
{
public:
    Lcdc();

    byte read(word address) override;
    void write(word address, byte value) override;

    bool background_on  () const;
    bool sprite_on      () const;
    int  sprite_size    () const;
    int  background_map () const;
    bool background_tile() const;
    bool window_on      () const;
    int  window_map     () const;
    bool lcd_on         () const;

    void load_state(State &state);
    void save_state(State &state);

private:
    byte value;
};
