// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/display/display.hpp"
#include "sdl/window_sdl.hpp"

#include <cstdint>

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

class DisplaySDL : public Display
{
public:
    DisplaySDL(SDL_Window *window);
    ~DisplaySDL();

    void display(int index = 0) override;
    void clear() override;
    void show () override;

private:
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *texture;
};
