// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/debug/debugger.hpp"

class Debugger_SDL : public Debugger
{
public:
    Debugger_SDL(GameBoy *gb);

private:
    void print(const std::string &msg) override;
};
