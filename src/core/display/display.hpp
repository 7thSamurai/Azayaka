// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

class Color;
class Settings;

class Display
{
public:
    Display();
    virtual ~Display();

    void update(const Color *video_buffer, bool draw_text = 1);

    virtual void display(int index = 0) = 0;
    virtual void clear() = 0;
    virtual void show () = 0;

    void resize(int w, int h, int num = 0);

    // If seconds is -1 then show until you call "clear_status_text"
    void set_status_text(const std::string &status_text, int seconds);
    void clear_status_text();

    void load_settings(Settings &settings);

protected:
    void draw_char(char c, Color *buffer, const Color &color);
    void draw_str(const std::string &str, int x, int y, const Color &color);

    const int display_width  = 160;
    const int display_height = 144;

    int correct_width, correct_height;
    int offset_x, offset_y;
    bool lock_aspect_ratio;

    std::string status_text, permanent_status_text;
    int status_time;

    Color *video_buffer;
};
