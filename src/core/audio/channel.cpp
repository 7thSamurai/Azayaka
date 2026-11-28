// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/audio/channel.hpp"
#include "core/defs.hpp"
#include "core/state.hpp"

Channel::Channel(GameBoy *gb) : Component(gb) {
    channel_enabled = 0;
    dac_enabled     = 0;

    output = 0;
}

byte Channel::get_output() const {
    return output;
}

bool Channel::is_enabled() const {
    return channel_enabled && dac_enabled;
}

void Channel::length_clock() {
    length_counter.step();

    if (length_counter.is_enabled() && length_counter.is_zero())
        channel_enabled = 0;
}

void Channel::sweep_clock() {
}

void Channel::envelope_clock() {
}

void Channel::set_frame_sequencer(int frame_sequencer) {
    length_counter.set_frame_sequencer(frame_sequencer);
}

void Channel::save_state(State &state) {
    length_counter.save_state(state);

    state.write8(channel_enabled);
    state.write8(dac_enabled);

    state.write8(output);
}

void Channel::load_state(State &state) {
    length_counter.load_state(state);

    channel_enabled = state.read8();
    dac_enabled     = state.read8();

    output = state.read8();
}
