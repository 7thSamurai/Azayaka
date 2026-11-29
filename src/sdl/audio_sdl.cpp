// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/audio_sdl.hpp"
#include "common/logger.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

void AudioSDL::audio_stream_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount) {
    (void)total_amount;

    AudioSDL *self = static_cast<AudioSDL*>(userdata);

    if (additional_amount <= 0 || self == nullptr || self->mutex == nullptr)
        return;

    SDL_LockMutex(self->mutex);

    const std::size_t capacity = self->audio_buffer.size();
    if (!self->started || capacity < 2) {
        SDL_UnlockMutex(self->mutex);
        return;
    }

    const std::size_t frame_bytes = sizeof(int16_t) * 2;
    const std::size_t requested_frames = static_cast<std::size_t>(additional_amount) / frame_bytes;
    const std::size_t available_frames = self->sample_count / 2;
    const std::size_t frames_to_put = std::min(available_frames, requested_frames);

    if (frames_to_put > 0) {
        const std::size_t samples_to_put = frames_to_put * 2;
        const std::size_t first_chunk = std::min(samples_to_put, capacity - self->read_pos);

        SDL_PutAudioStreamData(stream, &self->audio_buffer[self->read_pos], static_cast<int>(first_chunk * sizeof(int16_t)));

        const std::size_t second_chunk = samples_to_put - first_chunk;
        if (second_chunk > 0)
            SDL_PutAudioStreamData(stream, &self->audio_buffer[0], static_cast<int>(second_chunk * sizeof(int16_t)));

        self->read_pos = (self->read_pos + samples_to_put) % capacity;
        self->sample_count -= samples_to_put;

        if (self->cond != nullptr)
            SDL_SignalCondition(self->cond);
    }

    SDL_UnlockMutex(self->mutex);
}

AudioSDL::AudioSDL() {
    started = false;
    paused = true;
    subsystem_initialized = false;

    read_pos = 0;
    write_pos = 0;
    sample_count = 0;

    audio_stream = nullptr;
    mutex = nullptr;
    cond = nullptr;
}

AudioSDL::~AudioSDL() {
    stop();
}

int AudioSDL::start(unsigned int sample_rate, unsigned int buffer_size) {
    stop();

    this->sample_rate = sample_rate;
    this->buffer_size = buffer_size;

    const std::size_t capacity_frames = buffer_size > 0 ? buffer_size : 1;
    audio_buffer.assign(capacity_frames * 2, 0);
    clear_buffer_locked();

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        LOG_ERROR("Unable to initialize audio subsystem");
        return -1;
    }

    subsystem_initialized = true;
    LOG_DEBUG("Initialized audio subsystem");

    mutex = SDL_CreateMutex();
    cond  = SDL_CreateCondition();
    if (mutex == nullptr || cond == nullptr) {
        LOG_ERROR("Unable to create audio synchronization primitives: " + std::string(SDL_GetError()));
        stop();
        return -1;
    }

    SDL_AudioSpec spec;
    spec.format   = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq     = static_cast<int>(sample_rate);

    paused = true;
    started = true;
    audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_stream_callback, this);

    if (audio_stream == nullptr) {
        LOG_ERROR("Unable to open audio-device: " + std::string(SDL_GetError()));
        stop();
        return -1;
    }

    LOG_DEBUG("Opened audio-device");

    return 0;
}

void AudioSDL::stop() {
    const bool was_started = started;

    if (mutex != nullptr) {
        SDL_LockMutex(mutex);
        started = false;
        if (cond != nullptr)
            SDL_BroadcastCondition(cond);
        SDL_UnlockMutex(mutex);
    }
    else {
        started = false;
    }

    if (audio_stream != nullptr) {
        SDL_DestroyAudioStream(audio_stream);
        audio_stream = nullptr;
    }

    if (cond != nullptr) {
        SDL_DestroyCondition(cond);
        cond = nullptr;
    }

    if (mutex != nullptr) {
        SDL_DestroyMutex(mutex);
        mutex = nullptr;
    }

    if (subsystem_initialized) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        subsystem_initialized = false;
    }

    audio_buffer.clear();
    clear_buffer_locked();
    paused = true;

    if (was_started)
        LOG_DEBUG("Stopped audio-device");
}

void AudioSDL::pause(bool value) {
    if (audio_stream == nullptr)
        return;

    if (mutex != nullptr) {
        SDL_LockMutex(mutex);
        paused = value;
        if (cond != nullptr)
            SDL_BroadcastCondition(cond);
        SDL_UnlockMutex(mutex);
    }
    else {
        paused = value;
    }

    if (value)
        SDL_PauseAudioStreamDevice(audio_stream);
    else
        SDL_ResumeAudioStreamDevice(audio_stream);

    if (value)
        LOG_DEBUG("Paused audio-device");
    else
        LOG_DEBUG("Unpaused audio-device");
}

void AudioSDL::reset() {
    AudioDriver::reset();

    if (mutex != nullptr) {
        SDL_LockMutex(mutex);
        clear_buffer_locked();
        if (cond != nullptr)
            SDL_BroadcastCondition(cond);
        SDL_UnlockMutex(mutex);
    }
    else {
        clear_buffer_locked();
    }

    if (audio_stream != nullptr)
        SDL_ClearAudioStream(audio_stream);
}

void AudioSDL::set_sync_to_audio(bool sync_to_audio) {
    if (mutex != nullptr) {
        SDL_LockMutex(mutex);
        clear_buffer_locked();
        this->sync_to_audio = sync_to_audio;
        if (cond != nullptr)
            SDL_BroadcastCondition(cond);
        SDL_UnlockMutex(mutex);
    }
    else {
        this->sync_to_audio = sync_to_audio;
    }

    if (sync_to_audio)
        LOG_DEBUG("Syncing emulation to audio");
    else
        LOG_DEBUG("Not syncing emulation to audio");
}

void AudioSDL::internal_add_sample(int16_t left, int16_t right) {
    if (!started || mutex == nullptr)
        return;

    SDL_LockMutex(mutex);

    const std::size_t capacity = audio_buffer.size();
    if (capacity < 2 || !started) {
        SDL_UnlockMutex(mutex);
        return;
    }

    if (sync_to_audio && !paused) {
        while (started && sync_to_audio && !paused && sample_count >= capacity) {
            if (cond != nullptr)
                SDL_WaitConditionTimeout(cond, mutex, 10);
            else
                break;
        }
    }

    if (!started) {
        SDL_UnlockMutex(mutex);
        return;
    }

    if (sample_count >= capacity) {
        read_pos = (read_pos + 2) % capacity;
        sample_count -= 2;
    }

    audio_buffer[write_pos] = left;
    audio_buffer[write_pos + 1] = right;
    write_pos = (write_pos + 2) % capacity;
    sample_count += 2;

    SDL_UnlockMutex(mutex);
}

void AudioSDL::clear_buffer_locked() {
    read_pos = 0;
    write_pos = 0;
    sample_count = 0;
}
