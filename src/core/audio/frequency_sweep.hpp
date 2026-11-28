// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

class State;

class FrequencySweep
{
public:
    FrequencySweep();

    void step();

    bool is_enabled() const;

    void power_off();

    void set_nr10(byte value);
    void set_nr13(byte value);
    void set_nr14(byte value);

    byte get_nr10() const;

    int get_frequency();

    void trigger();

    void save_state(State &state);
    void load_state(State &state);

private:
    int calculate();

    bool enabled;
    bool overflow;
    bool has_negated;

    int timer;

    int frequency;
    int shadow_frequency;

    byte period;
    bool negate;
    byte shift;
};
