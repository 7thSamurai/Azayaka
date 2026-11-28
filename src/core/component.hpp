// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

class GameBoy;

class Component
{
public:
    Component(GameBoy *gb);
    virtual ~Component();

    virtual byte read(word address);
    virtual void write(word address, byte value);

    virtual byte read_instruction(word address);
    virtual byte read_operand    (word address);

protected:
    GameBoy *gb;
};
