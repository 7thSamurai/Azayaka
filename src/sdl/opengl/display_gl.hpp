// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/display/display.hpp"

namespace GL {
    class Shader;
    class Texture;
}

struct SDL_Window;

class DisplayGL : public Display
{
public:
    DisplayGL(SDL_Window *window);
    ~DisplayGL();

    DisplayGL(const DisplayGL &) = delete;
    DisplayGL &operator=(const DisplayGL &) = delete;

    void display(int index = 0) override;
    void clear() override;
    void show () override;

private:
    GL::Texture *texture;
    GL::Shader  *shader;

    unsigned int vao, vbo;

    SDL_Window *window;
    int width, height;
    int x_offset, y_offset;

    int frame_counter;
};
