// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"
#include "core/audio/length_counter.hpp"

class State;

class Channel : public Component
{
public:
    Channel(GameBoy *gb);

    virtual ~Channel() { }

    virtual void tick() = 0;
    virtual void power_off() = 0;

    byte get_output() const;
    bool is_enabled() const;

    void length_clock();
    virtual void sweep_clock();
    virtual void envelope_clock();

    void set_frame_sequencer(int frame_sequencer);

    virtual void save_state(State &state);
    virtual void load_state(State &state);

protected:
    LengthCounter length_counter;

    bool channel_enabled;
    bool dac_enabled;

    byte output;
};
