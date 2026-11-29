// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/opengl/display_gl.hpp"
#include "common/opengl/shader.hpp"
#include "common/opengl/texture.hpp"
#include "common/opengl/gl.hpp"
#include "common/logger.hpp"

#include <SDL3/SDL.h>

static const GLfloat vertices[] = {
    -1.0f,  1.0f,
    -1.0f, -1.0f,
     1.0f, -1.0f,

    -1.0f,  1.0f,
     1.0f, -1.0f,
     1.0f,  1.0f
};

static const GLfloat tex_coords[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 1.0f,

    0.0f, 0.0f,
    1.0f, 1.0f,
    1.0f, 0.0f
};

DisplayGL::DisplayGL(SDL_Window *window) {
    this->window = window;
    texture = nullptr;
    shader = nullptr;
    vao = 0;
    vbo = 0;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    texture = new GL::Texture;
    texture->create();

    const char *base_path = SDL_GetBasePath();
    std::string shader_dir;
    if (base_path != nullptr)
        shader_dir = base_path;
    else
        LOG_WARNING("SDL_GetBasePath failed, loading shaders relative to working directory: " + std::string(SDL_GetError()));

    shader = new GL::Shader;
    shader->create(shader_dir + "data/shaders/vertex.glsl", shader_dir + "data/shaders/frag.glsl");

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices) + sizeof(tex_coords), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(vertices), sizeof(tex_coords), tex_coords);
}

DisplayGL::~DisplayGL() {
    delete texture;
    texture = nullptr;

    delete shader;
    shader = nullptr;

    if (vao != 0) {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }

    if (vbo != 0) {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }
}

void DisplayGL::display(int index) {
    if (texture == nullptr || shader == nullptr)
        return;

    texture->update(video_buffer, display_width, display_height);

    glViewport(offset_x + (index*correct_width), offset_y, correct_width, correct_height);

    shader ->use();
    texture->use();

    shader->uniform1i("texture_sampler", 0);

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, (void*)sizeof(vertices));

    glDrawArrays(GL_TRIANGLES, 0, 6);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
}

void DisplayGL::clear() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void DisplayGL::show() {
    if (window != nullptr)
        SDL_GL_SwapWindow(window);
}
