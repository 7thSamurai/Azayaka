// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/opengl/display_gl.hpp"
#include "common/opengl/shader.hpp"
#include "common/opengl/texture.hpp"
#include "common/opengl/gl.hpp"

#include <SDL.h>
#include <iostream>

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

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    texture = new GL::Texture;
    texture->create();

    char *base_path = SDL_GetBasePath();

    shader = new GL::Shader;
    shader->create(std::string(base_path)+"data/shaders/vertex.glsl", std::string(base_path)+"data/shaders/frag.glsl");

    SDL_free(base_path);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices) + sizeof(tex_coords), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(vertices), sizeof(tex_coords), tex_coords);
}

DisplayGL::~DisplayGL() {
    delete texture;
    delete shader;

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

void DisplayGL::display(int index) {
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
    SDL_GL_SwapWindow(window);
}
