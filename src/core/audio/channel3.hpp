// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/audio/channel.hpp"

class Channel3 : public Channel
{
public:
    Channel3(GameBoy *gb);

    byte read(word address) override;
    void write(word address, byte value) override;

    void tick() override;
    void power_off() override;

    void save_state(State &state) override;
    void load_state(State &state) override;

private:
    byte wave_table[16];

    void trigger();

    int timer;
    int position;
    int ticks_since_read;
    int last_address;

    int frequency;
    byte volume_code;
};
