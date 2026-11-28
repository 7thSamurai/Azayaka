// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"
#include "core/types.hpp"
#include "core/input/input.hpp"

class Cpu;
class State;

class Joypad : public Component
{
public:
    Joypad(GameBoy *gb);

    void reset();

    void on_key_event(Input::ButtonType type, bool state);

    byte read(word address) override;
    void write(word address, byte value) override;

    void save_state(State &state);
    void load_state(State &state);

private:
    byte keys[2];
    byte column;
};
