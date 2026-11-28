// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"

class State;

class GbcReg : public Component
{
public:
    GbcReg(GameBoy *gb);

    byte read(word address);
    void write(word address, byte value);

    void save_state(State &state);
    void load_state(State &state);

private:
    byte ff6c, ff72, ff73, ff74, ff75;
};
