// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/audio/channel.hpp"
#include "core/audio/frequency_sweep.hpp"
#include "core/audio/volume_envelope.hpp"

class Channel1 : public Channel
{
public:
    Channel1(GameBoy *gb);

    byte read(word address) override;
    void write(word address, byte value) override;

    void tick() override;

    void sweep_clock() override;
    void envelope_clock() override;

    void power_off() override;

    void save_state(State &state) override;
    void load_state(State &state) override;

private:
    void trigger();

    const bool duty_table[4][8] = {
        {0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 0, 0, 0, 1, 1, 1},
        {0, 1, 1, 1, 1, 1, 1, 0}
    };

    FrequencySweep frequency_sweep;
    VolumeEnvelope volume_envelope;

    int timer;
    int sequence;

    byte duty;
};
