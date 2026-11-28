// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

class Joypad;
class Settings;

class Input
{
public:
    enum ButtonType {
        ButtonType_A,
        ButtonType_B,
        ButtonType_Up,
        ButtonType_Down,
        ButtonType_Left,
        ButtonType_Right,
        ButtonType_Start,
        ButtonType_Select
    };

    virtual ~Input() { }

    virtual std::string get_key_name(ButtonType button) const = 0;
    virtual void map_key(ButtonType button, const std::string &name) = 0;

    virtual void update() = 0;

    void bind_joypad(Joypad *joypad);

    void load_settings(Settings &settings, bool num);

protected:
    const static int num_of_buttons = 8;

    Joypad *joypad;
};
