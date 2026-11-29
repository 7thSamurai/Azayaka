// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/opengl/texture.hpp"
#include "common/opengl/gl.hpp"
#include "common/logger.hpp"

namespace GL {

Texture::Texture() : id(0), w(0), h(0) {
}

Texture::~Texture() {
    destroy();
}

void Texture::create() {
    destroy();

    LOG_DEBUG("Creating OpenGL texture...");

    glGenTextures(1, &id);

    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

void Texture::destroy() {
    if (id) {
        glDeleteTextures(1, &id);
        id = w = h = 0;
    }
}

void Texture::update(const Color *image, unsigned int width, unsigned int height) {
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
}

void Texture::use() const {
    glBindTexture(GL_TEXTURE_2D, id);
}

} // GL
