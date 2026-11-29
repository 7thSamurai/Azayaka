// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/audio/audio_driver.hpp"

#include <cstddef>
#include <cstdint>

struct SDL_AudioStream;
struct SDL_Condition;
struct SDL_Mutex;

class AudioSDL : public AudioDriver
{
public:
    AudioSDL();
    ~AudioSDL() override;

    AudioSDL(const AudioSDL &) = delete;
    AudioSDL &operator=(const AudioSDL &) = delete;

    int start(unsigned int sample_rate, unsigned int buffer_size) override;
    void stop() override;

    void pause(bool value) override;
    void reset() override;

    void set_sync_to_audio(bool sync_to_audio) override;

    static void audio_stream_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount);

private:
    void internal_add_sample(int16_t left, int16_t right) override;
    void clear_buffer_locked();

    bool started;
    bool paused;
    bool subsystem_initialized;

    std::size_t read_pos;
    std::size_t write_pos;
    std::size_t sample_count;

    SDL_AudioStream *audio_stream;
    SDL_Mutex *mutex;
    SDL_Condition *cond;
};
