// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/gpu/dmg_palette.hpp"
#include "core/state.hpp"

DmgPalette::DmgPalette() {
    palette = 0x00;

    for (int i = 0; i < 4; i++)
        colors[i] = Color{ 0x00, 0x00, 0x00, 0xFF };
}

byte DmgPalette::get_palette() const {
    return palette;
}

void DmgPalette::set_palette(byte palette) {
    this->palette = palette;

    for (int i = 0; i < 4; i++, palette >>= 2) {
        switch (palette & 0b11) {
            case 0: // White
                colors[i] = { 0xFF, 0xFF, 0xFF, 0xFF };
                break;
            case 1: // Light grey
                colors[i] = { 0xC0, 0xC0, 0xC0, 0xFF };
                break;
            case 2: // Dark grey
                colors[i] = { 0x60, 0x60, 0x60, 0xFF };
                break;
            case 3: // Black
                colors[i] = { 0x00, 0x00, 0x00, 0xFF };
        }
    }
}

const Color DmgPalette::operator [] (int i) const {
    return colors[i];
}

void DmgPalette::save_state(State &state) {
    state.write8(palette);
}

void DmgPalette::load_state(State &state) {
    set_palette(state.read8());
}
