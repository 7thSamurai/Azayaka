// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/opengl/shader.hpp"
#include "common/opengl/gl.hpp"
#include "common/logger.hpp"

#include <fstream>
#include <sstream>

namespace GL {

Shader::Shader() {
    vertex_shader = 0;
    frag_shader   = 0;
    program       = 0;
}

Shader::Shader(const std::string &vertex_path, const std::string &frag_path) {
    vertex_shader = 0;
    frag_shader   = 0;
    program       = 0;
    create(vertex_path, frag_path);
}

Shader::~Shader() {
    destroy();
}

void Shader::destroy() {
    if (program || vertex_shader || frag_shader)
        LOG_DEBUG("Deleting OpenGL stuff");

    if (program) {
        if (vertex_shader) glDetachShader(program, vertex_shader);
        if (frag_shader)   glDetachShader(program, frag_shader);
        glDeleteProgram(program);
        program = 0;
    }

    if (vertex_shader) {
        glDeleteShader(vertex_shader);
        vertex_shader = 0;
    }

    if (frag_shader) {
        glDeleteShader(frag_shader);
        frag_shader = 0;
    }
}

void Shader::create(const std::string &vertex_path, const std::string &frag_path) {
    destroy();

    vertex_shader = create_shader(vertex_path, GL_VERTEX_SHADER);
    frag_shader   = create_shader(frag_path, GL_FRAGMENT_SHADER);

    if (!vertex_shader || !frag_shader) {
        destroy();
        return;
    }

    program = glCreateProgram();

    glAttachShader(program, vertex_shader);
    glAttachShader(program, frag_shader);

    glLinkProgram(program);

    GLint status = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status != GL_TRUE)
        LOG_ERROR("Unable to link shader-program");
    else
        LOG_DEBUG("Successfully linked shader-program");
}

void Shader::use() const {
    if (program)
        glUseProgram(program);
}

void Shader::uniform1i(const std::string &name, int value) {
    if (!program)
        return;

    glUniform1i(find_uniform_location(name), value);
}

void Shader::uniform1f(const std::string &name, float value) {
    if (!program)
        return;

    glUniform1f(find_uniform_location(name), value);
}

int Shader::create_shader(const std::string &file_path, int type) {
    std::ifstream file(file_path);

    if (!file.is_open()) {
        LOG_ERROR("Unable to open shader source-file: " + file_path);
        return 0;
    }
    else
        LOG_DEBUG("Opened shader source-file: " + file_path);

    std::stringstream ss;
    ss << file.rdbuf();
    std::string source = ss.str();

    file.close();

    const char *source_pointer = source.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source_pointer, NULL);
    glCompileShader(shader);

    GLint status = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE)
        LOG_ERROR("Unable to compile shader: " + file_path);
    else
        LOG_DEBUG("Successfully compiled shader: " + file_path);

    return shader;
}

int Shader::find_uniform_location(const std::string &name) {
    if (!program)
        return -1;

    return glGetUniformLocation(program, name.c_str());
}

} // GL
