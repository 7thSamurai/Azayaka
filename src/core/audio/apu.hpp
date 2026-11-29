// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"
#include "core/types.hpp"
#include "core/audio/channel.hpp"

class AudioDriver;
class State;
class Settings;

class Apu : public Component
{
public:
    Apu(GameBoy *gb);
    ~Apu();

    void bind_audio_driver(AudioDriver *audio_driver);

    void tick();

    byte read(word address) override;
    void write(word address, byte value) override;

    void save_state(State &state);
    void load_state(State &state);

    void load_settings(Settings &settings);
    void set_volumes(const float volumes[4]);

private:
    void clear_regs();
    s16 convert_sample(float sample);

    Channel *channels[4];
    float volume[4];

    bool left_enables[4], right_enables[4];

    bool vin_left_enable, vin_right_enable;
    byte left_volume, right_volume;

    bool enabled;

    int frequency_counter;

    int frame_sequencer_counter;
    int frame_sequencer;

    AudioDriver *audio_driver;
};
