// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"

class State;

class Hdma : public Component
{
public:
    Hdma(GameBoy *gb);

    void tick();
    bool is_copying() const;

    byte read(word address) override;
    void write(word address, byte value) override;

    void save_state(State &state);
    void load_state(State &state);

    void set_hblank();

private:
    enum Mode {
        Mode_Gdma = 0,
        Mode_Hdma = 1
    };

    bool transfering, copying;
    Mode mode;

    word source;
    word dest;
    byte blocks;
};
