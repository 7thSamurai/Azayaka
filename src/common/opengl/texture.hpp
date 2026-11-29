// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

class Color;

namespace GL {

class Texture
{
public:
    Texture();
    ~Texture();

    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;

    void create();
    void destroy();

    void update(const Color *image, unsigned int width, unsigned int height);
    void use() const;

    inline unsigned int width () const { return w; }
    inline unsigned int height() const { return h; }

private:
    unsigned int id;
    unsigned int w, h;
};

} // GL
