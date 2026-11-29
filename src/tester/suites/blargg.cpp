// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/suite.hpp"
#include "core/gameboy.hpp"
#include "core/cpu/cpu.hpp"
#include "core/memory/mmu.hpp"

const char *BlarggSuite::name() const {
    return "blargg";
}

const char *BlarggSuite::title() const {
    return "Blargg's Tests";
}

bool BlarggSuite::done(GameBoy &gb) {
    auto pc = gb.cpu->get_pc();
    byte op = gb.mmu->read_byte(pc);

    if (op == 0x18 &&                      // jr
        gb.mmu->read_byte(pc+1) == 0xFE)   // -2
    {
        return true;
    }

    if (op == 0xC3 &&                             // jp
        gb.mmu->read_byte(pc+1) == (pc & 0xFF) && // LSB of pc
        gb.mmu->read_byte(pc+2) == (pc >> 8))     // MSB of pc
    {
        return true;
    }

    return false;
}
