// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

class State;

class LengthCounter
{
public:
    LengthCounter();

    void step();

    void set_nr4(byte value);

    bool is_enabled() const;
    bool is_zero() const;

    void set_length(byte length);
    void set_full_length(int full_length);

    void power_off(bool gbc_mode);

    void set_frame_sequencer(int frame_sequencer);

    void save_state(State &state);
    void load_state(State &state);

private:
    bool enabled;

    int full_length;
    int length;

    int frame_sequencer;
};
