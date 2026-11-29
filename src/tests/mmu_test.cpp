// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/component.hpp"
#include "core/gameboy.hpp"
#include "core/memory/mmu.hpp"

namespace {

class DummyComponent : public Component {
public:
    DummyComponent(GameBoy *gb) : Component(gb), value(0) {}

    byte read(word address) override {
        last_read_addr = address;
        return value;
    }

    void write(word address, byte val) override {
        last_write_addr = address;
        value = val;
    }

    word last_read_addr = 0;
    word last_write_addr = 0;
    byte value;
};

} // namespace

TEST(MmuTest, WramEchoRamAndHramAccess) {
    GameBoy gb;
    gb.gbc_mode = false;

    // WRAM Bank 0 (0xC000-0xCFFF) mirrored at Echo RAM (0xE000-0xEFFF)
    gb.mmu->write_byte(0xC123, 0x5A);
    EXPECT_EQ(gb.mmu->read_byte(0xC123), 0x5A);
    EXPECT_EQ(gb.mmu->read_byte(0xE123), 0x5A);

    gb.mmu->write_byte(0xE234, 0xA5);
    EXPECT_EQ(gb.mmu->read_byte(0xC234), 0xA5);

    // WRAM Bank 1 (0xD000-0xDFFF) mirrored at Echo RAM (0xF000-0xFDFF)
    gb.mmu->write_byte(0xD456, 0x7E);
    EXPECT_EQ(gb.mmu->read_byte(0xD456), 0x7E);
    EXPECT_EQ(gb.mmu->read_byte(0xF456), 0x7E);

    // HRAM (0xFF80-0xFFFE)
    gb.mmu->write_byte(0xFF80, 0x11);
    gb.mmu->write_byte(0xFFFE, 0x99);
    EXPECT_EQ(gb.mmu->read_byte(0xFF80), 0x11);
    EXPECT_EQ(gb.mmu->read_byte(0xFFFE), 0x99);

    // Unusable area (0xFEA0-0xFEFF)
    gb.mmu->write_byte(0xFEA0, 0x42);
    EXPECT_EQ(gb.mmu->read_byte(0xFEA0), 0x00);
}

TEST(MmuTest, GbcWramBankingViaSvkb) {
    GameBoy gb;
    gb.gbc_mode = true;

    // Bank 0 selects bank 1
    gb.mmu->write_byte(0xFF70, 0x00);
    EXPECT_EQ(gb.mmu->read_byte(0xFF70), 0xF8);
    gb.mmu->write_byte(0xD000, 0x11);

    // Switch to bank 3
    gb.mmu->write_byte(0xFF70, 0x03);
    EXPECT_EQ(gb.mmu->read_byte(0xFF70), 0xFB);
    EXPECT_EQ(gb.mmu->read_byte(0xD000), 0x00);
    gb.mmu->write_byte(0xD000, 0x33);

    // Switch to bank 7 (only lower 3 bits writable)
    gb.mmu->write_byte(0xFF70, 0xFF);
    EXPECT_EQ(gb.mmu->read_byte(0xFF70), 0xFF);
    gb.mmu->write_byte(0xD000, 0x77);

    // Verify bank 1, 3, and 7 retain distinct data
    gb.mmu->write_byte(0xFF70, 0x01);
    EXPECT_EQ(gb.mmu->read_byte(0xD000), 0x11);

    gb.mmu->write_byte(0xFF70, 0x03);
    EXPECT_EQ(gb.mmu->read_byte(0xD000), 0x33);

    gb.mmu->write_byte(0xFF70, 0x07);
    EXPECT_EQ(gb.mmu->read_byte(0xD000), 0x77);
}

TEST(MmuTest, InterruptAndKey1AndUnmappedRegisters) {
    GameBoy gb;

    // IE (0xFFFF)
    gb.mmu->write_byte(0xFFFF, 0x1F);
    EXPECT_EQ(gb.mmu->get_interrupt_enable(), 0x1F);
    EXPECT_EQ(gb.mmu->read_byte(0xFFFF), 0x1F);

    // IF (0xFF0F): lower 5 bits writable, upper 3 bits read back as 1
    gb.mmu->write_byte(0xFF0F, 0xFF);
    EXPECT_EQ(gb.mmu->get_interrupt_flags(), 0x1F);
    EXPECT_EQ(gb.mmu->read_byte(0xFF0F), 0xFF);

    gb.mmu->write_byte(0xFF0F, 0x05);
    EXPECT_EQ(gb.mmu->get_interrupt_flags(), 0x05);
    EXPECT_EQ(gb.mmu->read_byte(0xFF0F), 0xE5);

    // KEY1 (0xFF4D) in DMG vs GBC
    gb.gbc_mode = false;
    EXPECT_EQ(gb.mmu->read_byte(0xFF4D), 0xFF);

    gb.gbc_mode = true;
    gb.mmu->write_byte(0xFF4D, 0x01);
    EXPECT_EQ(gb.mmu->read_byte(0xFF4D), 0x7F);

    // Unmapped I/O returns 0xFF
    EXPECT_EQ(gb.mmu->read_byte(0xFF03), 0xFF);
    EXPECT_EQ(gb.mmu->read_byte(0xFF7F), 0xFF);
}

TEST(MmuTest, RegisterComponentRoutesReadsAndWrites) {
    GameBoy gb;
    DummyComponent comp(&gb);
    gb.mmu->register_component(&comp, 0xC000, 0xC00F);

    gb.mmu->write_byte(0xC005, 0x42);
    EXPECT_EQ(comp.last_write_addr, 0xC005);
    EXPECT_EQ(gb.mmu->read_byte(0xC005), 0x42);
    EXPECT_EQ(comp.last_read_addr, 0xC005);
}
