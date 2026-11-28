// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/audio/audio_driver.hpp"

#include <cstdint>

struct SDL_mutex;

class AudioSDL : public AudioDriver
{
public:
    AudioSDL();

    int start(unsigned int sample_rate, unsigned int buffer_size) override;
    void stop() override;

    void pause(bool value) override;
    void reset() override;

    void set_sync_to_audio(bool sync_to_audio) override;

    void callback(uint8_t *stream, int len);

private:
    void internal_add_sample(int16_t left, int16_t right) override;

    bool started;
    int device_id;

    SDL_mutex *mutex;
};
