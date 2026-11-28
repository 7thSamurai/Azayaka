// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/gpu/lcdc.hpp"
#include "core/defs.hpp"
#include "core/state.hpp"
#include "common/logger.hpp"
#include "common/string_utils.hpp"

Lcdc::Lcdc() : Component(nullptr) {
    value = 0x00;
}

byte Lcdc::read(word address) {
    if (address == 0xFF40)
        return value;

    LOG_WARNING("Lcdc::read can't access address 0x" + StringUtils::hex(address));

    return 0;
}

void Lcdc::write(word address, byte value) {
    if (address == 0xFF40) {
        this->value = value;
        return;
    }

    LOG_WARNING("Lcdc::write can't access address 0x" + StringUtils::hex(address));
}

bool Lcdc::background_on() const {
    return (value & BIT0) != 0;
}

bool Lcdc::sprite_on() const {
    return (value & BIT1) != 0;
}

int Lcdc::sprite_size() const {
    return (value & BIT2) ? 16 : 8;
}

int Lcdc::background_map() const {
    return (value & BIT3) ? 0x0400 : 0x0000;
}

bool Lcdc::background_tile() const {
    return (value & BIT4) != 0;
}

bool Lcdc::window_on() const {
    return (value & BIT5) != 0;
}

int Lcdc::window_map() const {
    return (value & BIT6) ? 0x0400 : 0x0000;
}

bool Lcdc::lcd_on() const {
    return (value & BIT7) != 0;
}

void Lcdc::load_state(State &state) {
    value = state.read8();
}

void Lcdc::save_state(State &state) {
    state.write8(value);
}
