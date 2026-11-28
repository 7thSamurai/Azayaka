// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"

class State;

class Dma : public Component
{
public:
    Dma(GameBoy *gb);

    void tick();

    byte read(word address) override;
    void write(word address, byte value) override;

    bool is_transfering() const;

    void save_state(State &state);
    void load_state(State &state);

private:
    bool enabled, restarting;
    int timer;

    word source;
    byte value;
};
