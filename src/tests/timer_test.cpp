// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/cpu/timer.hpp"
#include "core/defs.hpp"
#include "core/gameboy.hpp"
#include "core/memory/mmu.hpp"

namespace {

void tick_n(Timer *timer, int n) {
    for (int i = 0; i < n; i++)
        timer->tick();
}

} // namespace

TEST(TimerTest, DivIncrementsEvery256TicksAndResetsOnWrite) {
    GameBoy gb;
    EXPECT_EQ(gb.timer->read(0xFF04), 0x00);

    tick_n(gb.timer, 255);
    EXPECT_EQ(gb.timer->read(0xFF04), 0x00);

    gb.timer->tick();
    EXPECT_EQ(gb.timer->read(0xFF04), 0x01);

    tick_n(gb.timer, 256 * 4);
    EXPECT_EQ(gb.timer->read(0xFF04), 0x05);

    gb.timer->write(0xFF04, 0x99); // Any write resets DIV to 0
    EXPECT_EQ(gb.timer->read(0xFF04), 0x00);
}

TEST(TimerTest, TacMasksUpperBitsAndTimaCountsAtSelectedFrequencies) {
    GameBoy gb;

    // TAC reads upper 5 bits as 1
    gb.timer->write(0xFF07, 0x00);
    EXPECT_EQ(gb.timer->read(0xFF07), 0xF8);

    // Select fastest mode: TAC = 0x05 (enabled, bit 3 -> falling edge every 16 ticks)
    gb.timer->write(0xFF05, 0x00);
    gb.timer->write(0xFF07, 0x05);
    EXPECT_EQ(gb.timer->read(0xFF07), 0xFD);

    tick_n(gb.timer, 15);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x00);

    gb.timer->tick(); // Tick 16 -> falling edge on bit 3 (1<<3 = 8)
    EXPECT_EQ(gb.timer->read(0xFF05), 0x01);

    tick_n(gb.timer, 16 * 3);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x04);

    // Mode 00: bit 9 -> falling edge every 1024 ticks
    gb.timer->write(0xFF04, 0x00);
    gb.timer->write(0xFF05, 0x00);
    gb.timer->write(0xFF07, 0x04);
    tick_n(gb.timer, 1024);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x01);
}

TEST(TimerTest, OverflowTriggersInterruptAndReloadsFromTmaAfterDelay) {
    GameBoy gb;
    gb.timer->write(0xFF06, 0xAB); // TMA = 0xAB
    gb.timer->write(0xFF05, 0xFF); // TIMA = 0xFF
    gb.timer->write(0xFF07, 0x05); // Enabled, every 16 ticks

    // 16 ticks: TIMA wraps 0xFF -> 0x00, overflow=1, ticks_since_overflow=1
    tick_n(gb.timer, 16);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x00);
    EXPECT_EQ(gb.mmu->get_interrupt_flags() & BIT2, 0);

    // At ticks_since_overflow == 4 (3 more ticks): timer interrupt triggers
    tick_n(gb.timer, 3);
    EXPECT_NE(gb.mmu->get_interrupt_flags() & BIT2, 0);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x00);

    // At ticks_since_overflow == 5 (1 more tick): TIMA reloads from TMA
    gb.timer->tick();
    EXPECT_EQ(gb.timer->read(0xFF05), 0xAB);
}

TEST(TimerTest, WritingTimaCancelsOverflowAndWritingTmaDuringReloadUpdatesTima) {
    GameBoy gb;
    gb.timer->write(0xFF06, 0x44);
    gb.timer->write(0xFF05, 0xFF);
    gb.timer->write(0xFF07, 0x05);

    // Overflow occurs on tick 16 (ticks_since_overflow == 1)
    tick_n(gb.timer, 16);
    // Write to TIMA before tick 5 cancels overflow and interrupt
    gb.timer->write(0xFF05, 0x12);
    tick_n(gb.timer, 6);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x12);
    EXPECT_EQ(gb.mmu->get_interrupt_flags() & BIT2, 0);

    // Now test writing TMA on ticks_since_overflow == 5
    gb.timer->write(0xFF04, 0x00);
    gb.timer->write(0xFF05, 0xFF);
    tick_n(gb.timer, 16); // ticks_since_overflow == 1
    tick_n(gb.timer, 4);  // ticks_since_overflow == 5
    gb.timer->write(0xFF06, 0x77);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x77);
}

TEST(TimerTest, DisablingTimerWhileSelectedDivBitIsHighCausesTimaGlitch) {
    GameBoy gb;
    gb.timer->write(0xFF05, 0x00);
    gb.timer->write(0xFF07, 0x05); // bit 3 (value 8)

    // Advance 8 ticks so div & 8 is non-zero
    tick_n(gb.timer, 8);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x00);

    // Disable timer -> falling edge glitch increments TIMA
    gb.timer->write(0xFF07, 0x01);
    EXPECT_EQ(gb.timer->read(0xFF05), 0x01);
}
