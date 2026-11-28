// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

class State;

class VolumeEnvelope
{
public:
    VolumeEnvelope();

    void step();

    void power_off();

    void set_nr2(byte value);
    byte get_nr2() const;

    byte get_volume();

    void trigger();

    void save_state(State &state);
    void load_state(State &state);

private:
    bool finished;
    int timer;

    byte starting_volume;
    bool add_mode;
    byte period;

    byte volume;
};
