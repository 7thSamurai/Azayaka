// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <SDL3/SDL.h>

class Display;
class Color;

class WindowSDL
{
public:
    WindowSDL();
    ~WindowSDL();

    WindowSDL(const WindowSDL &) = delete;
    WindowSDL &operator=(const WindowSDL &) = delete;

    int create(const std::string &title, float scale, bool multiplayer, bool force_sdl);
    void destroy();

    void update(const Color *buffer);
    void update(const Color *buffer, int index);

    void clear();
    void show();

    void set_title(const std::string &title);
    void resize(int w, int h, int num);

    void set_fullscreen(bool fullscreen);

    void set_status_text(const std::string &status_text, int seconds);
    void clear_status_text();

    Display &get_display();

protected:
    SDL_Window *window;
    SDL_GLContext gl_context;

    Display *display;
    bool video_initialized;
};
