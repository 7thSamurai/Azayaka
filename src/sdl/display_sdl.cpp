// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/display_sdl.hpp"
#include "common/logger.hpp"

#include <SDL.h>

DisplaySDL::DisplaySDL(SDL_Window *window) {
    this->window = window;

    renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer == NULL)
        LOG_ERROR("Unable to create SDL Renderer: " + std::string(SDL_GetError()));

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, display_width, display_height);
    if (texture == NULL)
        LOG_ERROR("Unable to create SDL Texture: " + std::string(SDL_GetError()));

    // Clear the screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

DisplaySDL::~DisplaySDL() {
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
}

void DisplaySDL::display(int index) {
    SDL_Rect rect = {offset_x + (index*correct_width), offset_y, correct_width, correct_height};
    SDL_RenderSetViewport(renderer, &rect);

    SDL_UpdateTexture(texture, NULL, video_buffer, display_width*4);

    SDL_RenderCopy(renderer, texture, NULL, NULL);
}

void DisplaySDL::clear() {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
}

void DisplaySDL::show() {
    SDL_RenderPresent(renderer);
}
