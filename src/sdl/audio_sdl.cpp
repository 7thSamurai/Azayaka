// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/audio_sdl.hpp"
#include "common/logger.hpp"

#include <SDL3/SDL.h>

void AudioSDL::audio_stream_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount) {
    (void)total_amount;

    AudioSDL *self = (AudioSDL*)userdata;

    if (additional_amount <= 0)
        return;

    SDL_LockMutex(self->mutex);

    int available = (int)(self->audio_buffer.size() * sizeof(int16_t));

    if (available > 0) {
        int to_put = available < additional_amount ? available : additional_amount;
        SDL_PutAudioStreamData(stream, self->audio_buffer.data(), to_put);

        int samples_consumed = to_put / (int)sizeof(int16_t);
        self->audio_buffer.erase(self->audio_buffer.begin(), self->audio_buffer.begin() + samples_consumed);
    }

    SDL_UnlockMutex(self->mutex);
}

AudioSDL::AudioSDL() {
    started = false;
    audio_stream = nullptr;
    mutex = nullptr;
}

int AudioSDL::start(unsigned int sample_rate, unsigned int buffer_size) {
    this->sample_rate = sample_rate;
    this->buffer_size = buffer_size;

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        LOG_ERROR("Unable to initialize audio subsystem");
        return -1;
    }
    else {
        LOG_DEBUG("Initialized audio subsystem");
    }

    mutex = SDL_CreateMutex();

    SDL_AudioSpec spec;
    spec.format   = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq     = sample_rate;

    audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_stream_callback, this);

    if (audio_stream == nullptr) {
        LOG_ERROR("Unable to open audio-device: " + std::string(SDL_GetError()));
        return -1;
    }
    else
        LOG_DEBUG("Opened audio-device");

    started = true;

    return 0;
}

void AudioSDL::stop() {
    if (!started)
        return;

    started = false;

    if (audio_stream != nullptr) {
        SDL_DestroyAudioStream(audio_stream);
        audio_stream = nullptr;
    }

    SDL_QuitSubSystem(SDL_INIT_AUDIO);

    if (mutex != nullptr) {
        SDL_DestroyMutex(mutex);
        mutex = nullptr;
    }

    LOG_DEBUG("Stopped audio-device");
}

void AudioSDL::pause(bool value) {
    if (audio_stream == nullptr)
        return;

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

    SDL_LockMutex(mutex);
    audio_buffer.clear();
    SDL_UnlockMutex(mutex);
}

void AudioSDL::set_sync_to_audio(bool sync_to_audio) {
    SDL_LockMutex(mutex);

    audio_buffer.clear();
    this->sync_to_audio = sync_to_audio;

    SDL_UnlockMutex(mutex);

    if (sync_to_audio)
        LOG_DEBUG("Syncing emulation to audio");
    else
        LOG_DEBUG("Not syncing emulation to audio");
}

void AudioSDL::internal_add_sample(int16_t left, int16_t right) {
    if (sync_to_audio) {
        while ((audio_buffer.size() >> 1) > buffer_size)
            SDL_Delay(1);
    }

    audio_buffer.push_back(left);
    audio_buffer.push_back(right);
}
