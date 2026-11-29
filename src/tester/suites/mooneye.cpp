// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/suite.hpp"
#include "core/gameboy.hpp"
#include "core/cpu/cpu.hpp"
#include "core/memory/mmu.hpp"

const char *MooneyeSuite::name() const {
    return "mooneye";
}

const char *MooneyeSuite::title() const {
    return "Mooneye Test Suite";
}

bool MooneyeSuite::done(GameBoy &gb) {
    auto pc = gb.cpu->get_pc();
    byte op = gb.mmu->read_byte(pc);

    if (pc > 0 &&
        op == 0x18 &&                      // jr
        gb.mmu->read_byte(pc+1) == 0xFE && // -2
        gb.mmu->read_byte(pc-1) == 0x40)   // preceded by ld b, b
    {
        return true;
    }

    return false;
}
