// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/gpu/tile_attribute.hpp"
#include "core/defs.hpp"
#include "core/state.hpp"

TileAttribute::TileAttribute() {
    value = 0;
}

byte TileAttribute::read_byte() const {
    return value;
}

void TileAttribute::write_byte(byte value) {
    this->value = value;
}

int TileAttribute::pal_num() const {
    return value & 0b111;
}

int TileAttribute::vbank() const {
    return (value & BIT3) >> 3;
}

bool TileAttribute::x_flip() const {
    return value & BIT5;
}

bool TileAttribute::y_flip() const {
    return value & BIT6;
}

bool TileAttribute::priority() const {
    return value & BIT7;
}

void TileAttribute::save_state(State &state) {
    state.write8(value);
}

void TileAttribute::load_state(State &state) {
    value = state.read8();
}
