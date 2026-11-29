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

    // https://github.com/Gekkio/mooneye-test-suite#passfail-reporting
    if (pc > 0 &&
        op == 0x18 &&                      // jr
        gb.mmu->read_byte(pc+1) == 0xFE && // -2
        gb.mmu->read_byte(pc-1) == 0x40)   // preceded by ld b, b
    {
        return true;
    }

    return false;
}

TestSuite::CheckResult MooneyeSuite::check_result(GameBoy &gb, const std::string &name, TestContext * /*context*/) {
    // Visual tests in manual-only/ rely on screenshot checksum verification
    if (name.rfind("manual-only/", 0) == 0) {
        return CheckResult::UseChecksum;
    }

    // Check the registers
    int b = gb.cpu->get_reg8('b');
    int c = gb.cpu->get_reg8('c');
    int d = gb.cpu->get_reg8('d');
    int e = gb.cpu->get_reg8('e');
    int h = gb.cpu->get_reg8('h');
    int l = gb.cpu->get_reg8('l');

    // https://github.com/Gekkio/mooneye-test-suite#passfail-reporting
    if (b == 3 && c == 5 && d == 8 && e == 13 && h == 21 && l == 34) {
        return CheckResult::Passed;
    }

    return CheckResult::Failed;
}
