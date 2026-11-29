// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/cpu/cpu.hpp"
#include "core/defs.hpp"
#include "core/gameboy.hpp"
#include "core/memory/mmu.hpp"
#include "tests/test_helpers.hpp"

#include <vector>

using TestHelpers::TempDir;
using TestHelpers::load_program_into_gb;

class CpuTest : public ::testing::Test {
protected:
    TempDir dir{"azayaka_cpu"};
    GameBoy gb;

    void load_program(const std::vector<byte> &program, bool gbc_mode = false) {
        ASSERT_TRUE(load_program_into_gb(gb, dir, program, gbc_mode));
    }
};

TEST_F(CpuTest, InitialRegistersDmgAndGbcModes) {
    load_program({0x00}, false);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x01);
    EXPECT_EQ(gb.cpu->get_reg8('f'), 0xB0);
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0x00);
    EXPECT_EQ(gb.cpu->get_reg8('c'), 0x13);
    EXPECT_EQ(gb.cpu->get_reg8('d'), 0x00);
    EXPECT_EQ(gb.cpu->get_reg8('e'), 0xD8);
    EXPECT_EQ(gb.cpu->get_reg8('h'), 0x01);
    EXPECT_EQ(gb.cpu->get_reg8('l'), 0x4D);
    EXPECT_EQ(gb.cpu->get_pc(), 0x0100);
    EXPECT_EQ(gb.cpu->get_sp(), 0xFFFE);

    GameBoy gb_gbc;
    ASSERT_TRUE(load_program_into_gb(gb_gbc, dir, {0x00}, true, "gbc.gbc"));
    EXPECT_EQ(gb_gbc.cpu->get_reg8('a'), 0x11);
    EXPECT_EQ(gb_gbc.cpu->get_reg8('f'), 0x80);
    EXPECT_EQ(gb_gbc.cpu->get_reg8('d'), 0xFF);
    EXPECT_EQ(gb_gbc.cpu->get_reg8('e'), 0x56);
    EXPECT_EQ(gb_gbc.cpu->get_reg8('h'), 0x00);
    EXPECT_EQ(gb_gbc.cpu->get_reg8('l'), 0x0D);
}

TEST_F(CpuTest, RegisterAccessorsMaskLowerNibbleOfF) {
    load_program({0x00});
    EXPECT_EQ(gb.cpu->set_reg16('a', 'f', 0x12FF), 0);
    EXPECT_EQ(gb.cpu->get_reg16('a', 'f'), 0x12F0);

    EXPECT_EQ(gb.cpu->set_reg16('b', 'c', 0xBEEF), 0);
    EXPECT_EQ(gb.cpu->get_reg16('b', 'c'), 0xBEEF);

    EXPECT_EQ(gb.cpu->get_reg8('z'), -1);
    EXPECT_EQ(gb.cpu->set_reg8('z', 1), -1);
    EXPECT_EQ(gb.cpu->get_reg16('x', 'y'), -1);
    EXPECT_EQ(gb.cpu->set_reg16('x', 'y', 1), -1);
}

TEST_F(CpuTest, ArithmeticAndFlagInstructions) {
    // Test ADD, ADC, SUB, SBC, DAA, CPL, SCF, CCF
    // 0x0100: LD A, 0x0F (3E 0F)
    // 0x0102: ADD A, 0x01 (C6 01) -> A=0x10, H=1, Z=0, N=0, C=0
    // 0x0104: SCF (37) -> C=1
    // 0x0105: ADC A, 0xEF (CE EF) -> 0x10 + 0xEF + 1 = 0x00, Z=1, H=1, C=1
    // 0x0107: SUB 0x01 (D6 01) -> A=0xFF, N=1, H=1, C=1, Z=0
    // 0x0109: SBC A, 0xFE (DE FE) -> 0xFF - 0xFE - 1 = 0x00, Z=1, N=1, H=0, C=0
    load_program({
        0x3E, 0x0F,
        0xC6, 0x01,
        0x37,
        0xCE, 0xEF,
        0xD6, 0x01,
        0xDE, 0xFE,
    });

    gb.cpu->step(); // LD A, 0x0F
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x0F);

    gb.cpu->step(); // ADD A, 0x01
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x10);
    EXPECT_EQ(gb.cpu->get_reg8('f'), HF);

    gb.cpu->step(); // SCF
    EXPECT_EQ(gb.cpu->get_reg8('f'), CF);

    gb.cpu->step(); // ADC A, 0xEF
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x00);
    EXPECT_EQ(gb.cpu->get_reg8('f'), ZF | HF | CF);

    gb.cpu->step(); // SUB 0x01
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0xFF);
    EXPECT_EQ(gb.cpu->get_reg8('f'), NF | HF | CF);

    gb.cpu->step(); // SBC A, 0xFE
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x00);
    EXPECT_EQ(gb.cpu->get_reg8('f'), ZF | NF);
}

TEST_F(CpuTest, BcdDaaAndBitwiseOps) {
    // 0x15 + 0x27 = 0x3C -> DAA -> 0x42
    // Then CPL -> ~0x42 = 0xBD, N=1, H=1
    // Then AND 0x0F -> 0x0D, H=1
    // Then XOR 0x0D -> 0x00, Z=1
    // Then OR 0x55 -> 0x55
    load_program({
        0x3E, 0x15, // LD A, 0x15
        0xC6, 0x27, // ADD A, 0x27
        0x27,       // DAA
        0x2F,       // CPL
        0xE6, 0x0F, // AND 0x0F
        0xEE, 0x0D, // XOR 0x0D
        0xF6, 0x55, // OR 0x55
    });

    gb.cpu->step();
    gb.cpu->step();
    gb.cpu->step(); // DAA
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x42);

    gb.cpu->step(); // CPL
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0xBD);
    EXPECT_TRUE(gb.cpu->get_reg8('f') & (NF | HF));

    gb.cpu->step(); // AND
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x0D);
    EXPECT_EQ(gb.cpu->get_reg8('f'), HF);

    gb.cpu->step(); // XOR
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x00);
    EXPECT_EQ(gb.cpu->get_reg8('f'), ZF);

    gb.cpu->step(); // OR
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x55);
    EXPECT_EQ(gb.cpu->get_reg8('f'), 0x00);
}

TEST_F(CpuTest, StackPushPopCallAndRet) {
    // 0x0100: LD SP, 0xDFF0 (31 F0 DF)
    // 0x0103: LD BC, 0x1234 (01 34 12)
    // 0x0106: PUSH BC       (C5)
    // 0x0107: POP DE        (D1)
    // 0x0108: CALL 0x0110   (CD 10 01)
    // 0x010B: NOP           (00)
    // ...
    // 0x0110: LD A, 0x77    (3E 77)
    // 0x0112: RET           (C9)
    std::vector<byte> prog(0x20, 0x00);
    prog[0x00] = 0x31; prog[0x01] = 0xF0; prog[0x02] = 0xDF;
    prog[0x03] = 0x01; prog[0x04] = 0x34; prog[0x05] = 0x12;
    prog[0x06] = 0xC5;
    prog[0x07] = 0xD1;
    prog[0x08] = 0xCD; prog[0x09] = 0x10; prog[0x0A] = 0x01;
    prog[0x10] = 0x3E; prog[0x11] = 0x77;
    prog[0x12] = 0xC9;

    load_program(prog);

    gb.cpu->step(); // LD SP, 0xDFF0
    EXPECT_EQ(gb.cpu->get_sp(), 0xDFF0);

    gb.cpu->step(); // LD BC, 0x1234
    gb.cpu->step(); // PUSH BC
    EXPECT_EQ(gb.cpu->get_sp(), 0xDFEE);
    EXPECT_EQ(gb.mmu->read_byte(0xDFEF), 0x12);
    EXPECT_EQ(gb.mmu->read_byte(0xDFEE), 0x34);

    gb.cpu->step(); // POP DE
    EXPECT_EQ(gb.cpu->get_reg16('d', 'e'), 0x1234);
    EXPECT_EQ(gb.cpu->get_sp(), 0xDFF0);

    gb.cpu->step(); // CALL 0x0110
    EXPECT_EQ(gb.cpu->get_pc(), 0x0110);
    EXPECT_EQ(gb.cpu->get_sp(), 0xDFEE);

    gb.cpu->step(); // LD A, 0x77
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x77);

    gb.cpu->step(); // RET
    EXPECT_EQ(gb.cpu->get_pc(), 0x010B);
    EXPECT_EQ(gb.cpu->get_sp(), 0xDFF0);
}

TEST_F(CpuTest, ConditionalBranchesAndAddSp) {
    // 0x0100: LD SP, 0xDFF0 (31 F0 DF)
    // 0x0103: ADD SP, -4    (E8 FC) -> SP = 0xDFEC
    // 0x0105: LD HL, SP+2   (F8 02) -> HL = 0xDFEE
    // 0x0107: XOR A         (AF)    -> Z=1
    // 0x0108: JR Z, +2      (28 02) -> PC = 0x010C
    // 0x010A: LD A, 0x99    (3E 99) -> skipped
    // 0x010C: LD A, 0x42    (3E 42)
    load_program({
        0x31, 0xF0, 0xDF,
        0xE8, 0xFC,
        0xF8, 0x02,
        0xAF,
        0x28, 0x02,
        0x3E, 0x99,
        0x3E, 0x42,
    });

    gb.cpu->step(); // LD SP
    gb.cpu->step(); // ADD SP, -4
    EXPECT_EQ(gb.cpu->get_sp(), 0xDFEC);

    gb.cpu->step(); // LD HL, SP+2
    EXPECT_EQ(gb.cpu->get_reg16('h', 'l'), 0xDFEE);

    gb.cpu->step(); // XOR A
    gb.cpu->step(); // JR Z, +2
    EXPECT_EQ(gb.cpu->get_pc(), 0x010C);

    gb.cpu->step(); // LD A, 0x42
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x42);
}

TEST_F(CpuTest, CbPrefixRotatesShiftsAndBits) {
    // 0x0100: LD B, 0x81  (06 81)
    // 0x0102: RLC B       (CB 00) -> B=0x03, C=1
    // 0x0104: SWAP B      (CB 30) -> B=0x30
    // 0x0106: SRL B       (CB 38) -> B=0x18, C=0
    // 0x0108: BIT 4, B    (CB 60) -> Z=0, H=1
    // 0x010A: RES 4, B    (CB A0) -> B=0x08
    // 0x010C: SET 7, B    (CB F8) -> B=0x88
    // 0x010E: SRA B       (CB 28) -> B=0xC4, C=0
    load_program({
        0x06, 0x81,
        0xCB, 0x00,
        0xCB, 0x30,
        0xCB, 0x38,
        0xCB, 0x60,
        0xCB, 0xA0,
        0xCB, 0xF8,
        0xCB, 0x28,
    });

    gb.cpu->step(); // LD B, 0x81
    gb.cpu->step(); // RLC B
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0x03);
    EXPECT_TRUE(gb.cpu->get_reg8('f') & CF);

    gb.cpu->step(); // SWAP B
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0x30);

    gb.cpu->step(); // SRL B
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0x18);
    EXPECT_FALSE(gb.cpu->get_reg8('f') & CF);

    gb.cpu->step(); // BIT 4, B
    EXPECT_FALSE(gb.cpu->get_reg8('f') & ZF);
    EXPECT_TRUE(gb.cpu->get_reg8('f') & HF);

    gb.cpu->step(); // RES 4, B
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0x08);

    gb.cpu->step(); // SET 7, B
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0x88);

    gb.cpu->step(); // SRA B
    EXPECT_EQ(gb.cpu->get_reg8('b'), 0xC4);
}

TEST_F(CpuTest, InterruptEnableDelayAndVectorDispatch) {
    // 0x0100: EI      (FB) -> enables IME after next instruction
    // 0x0101: NOP     (00) -> interrupt should fire after this instruction
    // 0x0102: NOP     (00)
    // At 0x0050 (Timer ISR, placed via ROM? BootRom is disabled at 0x0100+ so ROM handles 0x0000..0x00FF)
    auto rom = TestHelpers::make_rom_image(0x8000);
    rom[0x0050] = 0x3E; // LD A, 0x99
    rom[0x0051] = 0x99;
    rom[0x0052] = 0xD9; // RETI
    rom[0x0100] = 0xFB; // EI
    rom[0x0101] = 0x00; // NOP
    rom[0x0102] = 0x00; // NOP

    std::string rom_path = dir.file("intr.gb");
    ASSERT_TRUE(TestHelpers::write_binary_file(rom_path, rom));
    std::string err;
    ASSERT_EQ(gb.load_rom_force_mode(rom_path, err, false), 0);
    gb.rom->set_save_enabled(false);
    gb.init();

    gb.mmu->set_interrupt_enable(BIT2); // Timer interrupt
    gb.cpu->trigger_interrupt(INT50);

    // EI executes; IME is NOT yet active during EI itself, so no interrupt dispatch yet
    gb.cpu->step();
    EXPECT_EQ(gb.cpu->get_pc(), 0x0101);

    // NOP executes with Mode_EnableIME -> sets IME=1, runs NOP, then dispatches INT50 -> PC=0x0050
    gb.cpu->step();
    EXPECT_EQ(gb.cpu->get_pc(), 0x0050);
    EXPECT_EQ(gb.mmu->get_interrupt_flags() & BIT2, 0);

    gb.cpu->step(); // LD A, 0x99
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x99);

    gb.cpu->step(); // RETI
    EXPECT_EQ(gb.cpu->get_pc(), 0x0102);
}

TEST_F(CpuTest, HaltWakesOnPendingInterruptAndHaltBug) {
    // Part 1: Normal HALT with IME=1 wakes on interrupt
    auto rom = TestHelpers::make_rom_image(0x8000);
    rom[0x0060] = 0xD9; // RETI at Joypad ISR
    rom[0x0100] = 0xFB; // EI
    rom[0x0101] = 0x76; // HALT
    rom[0x0102] = 0x3E; // LD A, 0x11
    rom[0x0103] = 0x11;

    std::string rom_path = dir.file("halt.gb");
    ASSERT_TRUE(TestHelpers::write_binary_file(rom_path, rom));
    std::string err;
    ASSERT_EQ(gb.load_rom_force_mode(rom_path, err, false), 0);
    gb.rom->set_save_enabled(false);
    gb.init();

    gb.mmu->set_interrupt_enable(BIT4);
    gb.cpu->step(); // EI
    gb.cpu->step(); // HALT (now in Mode_Halt)
    EXPECT_EQ(gb.cpu->get_pc(), 0x0102);

    // Step while halted with no pending interrupt -> PC stays at 0x0102
    gb.cpu->step();
    EXPECT_EQ(gb.cpu->get_pc(), 0x0102);

    // Trigger Joypad interrupt -> wakes and jumps to 0x0060
    gb.cpu->trigger_interrupt(INT60);
    gb.cpu->step();
    EXPECT_EQ(gb.cpu->get_pc(), 0x0060);

    // Part 2: HALT bug when IME=0 and (IE & IF) != 0 -> next byte fetched twice
    GameBoy gb2;
    ASSERT_TRUE(load_program_into_gb(gb2, dir, {
        0xF3, // DI
        0x76, // HALT
        0x3C, // INC A (PC fails to increment on first fetch -> runs INC A twice)
        0x00,
    }, false, "haltbug.gb"));

    gb2.cpu->set_reg8('a', 0x00);
    gb2.mmu->set_interrupt_enable(BIT0);
    gb2.cpu->trigger_interrupt(INT40);

    gb2.cpu->step(); // DI
    gb2.cpu->step(); // HALT -> enters Mode_HaltBug
    gb2.cpu->step(); // Executes 0x3C (INC A) with pc-- -> PC still at 0x0102
    EXPECT_EQ(gb2.cpu->get_reg8('a'), 0x01);
    EXPECT_EQ(gb2.cpu->get_pc(), 0x0102);

    gb2.cpu->step(); // Executes 0x3C (INC A) normally -> PC moves to 0x0103
    EXPECT_EQ(gb2.cpu->get_reg8('a'), 0x02);
    EXPECT_EQ(gb2.cpu->get_pc(), 0x0103);
}
