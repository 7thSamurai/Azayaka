// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/audio/audio_driver.hpp"

#include <cstdint>

struct SDL_AudioStream;
struct SDL_Mutex;

class AudioSDL : public AudioDriver
{
public:
    AudioSDL();

    int start(unsigned int sample_rate, unsigned int buffer_size) override;
    void stop() override;

    void pause(bool value) override;
    void reset() override;

    void set_sync_to_audio(bool sync_to_audio) override;

    static void audio_stream_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount);

private:
    void internal_add_sample(int16_t left, int16_t right) override;

    bool started;

    SDL_AudioStream *audio_stream;
    SDL_Mutex *mutex;
};
