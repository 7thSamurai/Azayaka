// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/audio/channel.hpp"
#include "core/audio/volume_envelope.hpp"

class Channel4 : public Channel
{
public:
    Channel4(GameBoy *gb);

    byte read(word address) override;
    void write(word address, byte value) override;

    void tick() override;
    void envelope_clock() override;
    void power_off() override;

    void save_state(State &state) override;
    void load_state(State &state) override;

private:
    void trigger();

    const int divisors[8] = { 8, 16, 32, 48, 64, 80, 96, 112 };

    VolumeEnvelope volume_envelope;

    int timer;
    int clock_shift;
    bool width_mode;
    int divisor_code;

    int lfsr;
};
