// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

namespace GL {

class Shader
{
public:
    Shader();
    Shader(const std::string &vertex_path, const std::string &frag_path);

    ~Shader();

    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;

    void create(const std::string &vertex_path, const std::string &frag_path);
    void destroy();
    void use() const;

    void uniform1i(const std::string &name, int value);
    void uniform1f(const std::string &name, float value);

private:
    int create_shader(const std::string &file_path, int type);
    int find_uniform_location(const std::string &name);

    int vertex_shader, frag_shader;
    int program;
};

} // GL
