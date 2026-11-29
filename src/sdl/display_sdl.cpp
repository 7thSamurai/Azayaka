// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/display_sdl.hpp"
#include "common/logger.hpp"

#include <SDL3/SDL.h>

DisplaySDL::DisplaySDL(SDL_Window *window) {
    this->window = window;
    renderer = nullptr;
    texture = nullptr;

    if (window == nullptr) {
        LOG_ERROR("DisplaySDL requires a valid SDL_Window");
        return;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (renderer == nullptr) {
        LOG_ERROR("Unable to create SDL Renderer: " + std::string(SDL_GetError()));
        return;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, display_width, display_height);
    if (texture == nullptr)
        LOG_ERROR("Unable to create SDL Texture: " + std::string(SDL_GetError()));

    // Clear the screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

DisplaySDL::~DisplaySDL() {
    if (texture != nullptr) {
        SDL_DestroyTexture(texture);
        texture = nullptr;
    }

    if (renderer != nullptr) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
}

void DisplaySDL::display(int index) {
    if (renderer == nullptr || texture == nullptr)
        return;

    SDL_FRect rect = {
        static_cast<float>(offset_x + (index*correct_width)),
        static_cast<float>(offset_y),
        static_cast<float>(correct_width),
        static_cast<float>(correct_height)
    };

    SDL_SetRenderViewport(renderer, NULL);
    SDL_UpdateTexture(texture, NULL, video_buffer, display_width*4);
    SDL_RenderTexture(renderer, texture, NULL, &rect);
}

void DisplaySDL::clear() {
    if (renderer == nullptr)
        return;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

void DisplaySDL::show() {
    if (renderer == nullptr)
        return;

    SDL_RenderPresent(renderer);
}
