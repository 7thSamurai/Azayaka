// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

class Display;
class Color;

struct SDL_Window;

class WindowSDL
{
public:
    WindowSDL();
    ~WindowSDL();

    int create(const std::string &title, float scale, bool multiplayer, bool force_sdl);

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
    void *gl_context;

    Display *display;
};
