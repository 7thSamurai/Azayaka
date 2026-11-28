// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/input/input.hpp"

class InputSDL : public Input
{
public:
    InputSDL();

    std::string get_key_name(ButtonType button) const override;
    void map_key(ButtonType button, const std::string &name) override;

    void update() override;

    void reset();

private:
    struct Button {
        int scancode;
        bool state;
    };

    std::string get_name_from_scancode(int scancode) const;
    int get_scancode_from_name(const std::string &name) const;

    Button buttons[num_of_buttons];
};
