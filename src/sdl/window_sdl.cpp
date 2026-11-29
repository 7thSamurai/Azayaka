// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/window_sdl.hpp"
#include "sdl/display_sdl.hpp"
#include "sdl/opengl/display_gl.hpp"
#include "core/display/display.hpp"
#include "common/logger.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

WindowSDL::WindowSDL() {
    window     = nullptr;
    gl_context = nullptr;
    display    = nullptr;
    video_initialized = false;

    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        LOG_ERROR("Unable to initialize video subsystem");
    else {
        video_initialized = true;
        LOG_DEBUG("Initialized video subsystem");
    }
}

WindowSDL::~WindowSDL() {
    destroy();
}

void WindowSDL::destroy() {
    if (display != nullptr) {
#ifdef USE_GL
        if (gl_context != nullptr && window != nullptr)
            SDL_GL_MakeCurrent(window, gl_context);
#endif
        delete display;
        display = nullptr;
    }

    if (gl_context != nullptr) {
        SDL_GL_DestroyContext(gl_context);
        gl_context = nullptr;
    }

    if (window != nullptr) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    if (video_initialized) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        video_initialized = false;
    }
}

int WindowSDL::create(const std::string &title, float scale, bool multiplayer, bool force_sdl) {
    destroy();

    if (!video_initialized) {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
            LOG_ERROR("Unable to initialize video subsystem");
            return -1;
        }

        video_initialized = true;
        LOG_DEBUG("Initialized video subsystem");
    }

    SDL_WindowFlags window_flags = 0;

#ifdef USE_GL
    if (!force_sdl) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        window_flags |= SDL_WINDOW_OPENGL;
    }
#endif

    int win_w = multiplayer ? static_cast<int>(320*scale) : static_cast<int>(160*scale);
    int win_h = static_cast<int>(144*scale);

    window = SDL_CreateWindow(title.c_str(), win_w, win_h, window_flags);

    if (window == nullptr) {
        LOG_ERROR("Unable to create window: " + std::string(SDL_GetError()));
        destroy();
        return -1;
    }
    else
        LOG_DEBUG("Created window");

#ifdef USE_GL
    if (force_sdl) {
        gl_context = nullptr;
        LOG_DEBUG("Forcing SDL as the video-driver");
    }

    else {
        gl_context = SDL_GL_CreateContext(window);
        if (gl_context == nullptr) {
            LOG_NOTICE("Could not create OpenGL context (" + std::string(SDL_GetError()) + "), falling back to SDL video-driver");
        }
        else {
            LOG_DEBUG("Created OpenGL context");

            // Get the OpenGL version
            int major = 0, minor = 0;
            glGetIntegerv(GL_MAJOR_VERSION, &major);
            glGetIntegerv(GL_MINOR_VERSION, &minor);

            LOG_DEBUG("Got OpenGL " + std::to_string(major) + "." + std::to_string(minor));

            // Make sure the OpenGL version is new enough
            if (major*100 + minor < 303) {
                SDL_GL_DestroyContext(gl_context);
                gl_context = nullptr;

                LOG_NOTICE("Could not get new enough OpenGL(3.3 required), falling back to SDL video-driver");
            }
        }
    }

    if (gl_context != nullptr) {
        SDL_GL_SetSwapInterval(0);
        display = new DisplayGL(window);
    }
    else
        display = new DisplaySDL(window);
#else
    (void)force_sdl;
    LOG_DEBUG("Only SDL was enabled as the video-driver at compile-time");
    display = new DisplaySDL(window);
#endif

    SDL_SetWindowResizable(window, true);
    SDL_SetWindowMinimumSize(window, multiplayer ? 320 : 160, 144);
    SDL_HideCursor();

    if (multiplayer)
        display->resize(320*scale, 144*scale, 1);
    else
        display->resize(160*scale, 144*scale, 0);

    return 0;
}

void WindowSDL::update(const Color *buffer) {
    if (display == nullptr)
        return;

    display->clear();

    display->update(buffer);
    display->display(0);

    display->show();
}

void WindowSDL::update(const Color *screen_buffer, int index) {
    if (display == nullptr)
        return;

    if (index) {
        display->update(screen_buffer, false);
        display->display(1);
    }

    else {
        display->update(screen_buffer, true);
        display->display(0);
    }
}

void WindowSDL::clear() {
    if (display == nullptr)
        return;

    display->clear();
}

void WindowSDL::show() {
    if (display == nullptr)
        return;

    display->show();
}

void WindowSDL::set_title(const std::string &title) {
    if (window == nullptr)
        return;

    SDL_SetWindowTitle(window, title.c_str());
}

void WindowSDL::resize(int w, int h, int num) {
    if (display == nullptr)
        return;

    display->resize(w, h, num);
}

void WindowSDL::set_fullscreen(bool fullscreen) {
    if (window == nullptr)
        return;

    if (fullscreen) {
        LOG_DEBUG("Switching to fullscreen");
        SDL_SetWindowFullscreen(window, true);
    }
    else {
        LOG_DEBUG("Switching back from fullscreen");
        SDL_SetWindowFullscreen(window, false);
    }
}

void WindowSDL::set_status_text(const std::string &status_text, int seconds) {
    if (display == nullptr)
        return;

    display->set_status_text(status_text, seconds);
}

void WindowSDL::clear_status_text() {
    if (display == nullptr)
        return;

    display->clear_status_text();
}

Display &WindowSDL::get_display() {
    return *display;
}
