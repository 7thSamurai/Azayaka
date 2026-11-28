// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/rom/cart.hpp"

class Mbc : public Cart {
public:
    Mbc(int rom_size_num, int ram_size_num);

    bool ram_enabled() const;
    int get_ram_bank() const;
    int get_rom_bank() const;

    virtual void save_state(State &state);
    virtual void load_state(State &state);

    int get_usage(word address) override;

protected:
    u32 rom_offset;
    u32 ram_offset;

    bool ram_on;
    word rom_bank; // Mbc5 needs 16-bit
    byte ram_bank;

    word rom_bank_mask;
    word ram_bank_mask;
};
