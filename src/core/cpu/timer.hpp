// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"
#include "core/types.hpp"

class State;

class Timer : public Component
{
public:
    Timer(GameBoy *gb);

    byte read(word address) override;
    void write(word address, byte value) override;

    void tick();

    void save_state(State &state);
    void load_state(State &state);

private:
    void tima_glitch(bool old_enabled, word old_bit);

    word div;  // Divider Register
    byte tima; // Timer counter
    byte tma;  // Timer Modulo
    byte tac;  // Timer Control

    const byte bits[4] = { 9, 3, 5, 7 };

    bool timer_enabled; // Is the timer enabled
    word current_bit;
    bool last_bit;

    bool overflow;
    int ticks_since_overflow;
};
