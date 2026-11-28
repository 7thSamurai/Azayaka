// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "sdl/debugger_sdl.hpp"

#include <iostream>

Debugger_SDL::Debugger_SDL(GameBoy *gb) : Debugger(gb) {
}

void Debugger_SDL::print(const std::string &msg) {
    std::cout << msg << std::endl;
}
