// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/audio/apu.hpp"
#include "core/audio/audio_driver.hpp"
#include "core/cpu/cpu.hpp"
#include "core/gameboy.hpp"
#include "core/memory/mmu.hpp"
#include "core/rewinder.hpp"
#include "core/rom/rom.hpp"
#include "core/settings.hpp"
#include "core/state.hpp"
#include "core/tools/disassembler.hpp"
#include "tests/test_helpers.hpp"

#include <string>
#include <vector>

using TestHelpers::TempDir;
using TestHelpers::load_program_into_gb;

TEST(StateTest, MemoryAndFileRoundTripAndGameBoyStateRestore) {
    TempDir dir("azayaka_state");

    // 1. State_Memory primitives
    State_Memory mem;
    EXPECT_TRUE(mem.is_empty());
    mem.write8(0x12);
    mem.write16(0x3456);
    mem.write32(0x789ABCDEu);
    const u8 raw[3] = {0xAA, 0xBB, 0xCC};
    mem.write_data(raw, 3);
    EXPECT_EQ(mem.size(), 10u);

    EXPECT_EQ(mem.read8(), 0x12);
    EXPECT_EQ(mem.read16(), 0x3456);
    EXPECT_EQ(mem.read32(), 0x789ABCDEu);
    u8 out[3] = {};
    mem.read_data(out, 3);
    EXPECT_EQ(out[0], 0xAA);
    EXPECT_EQ(out[1], 0xBB);
    EXPECT_EQ(out[2], 0xCC);
    EXPECT_TRUE(mem.is_empty());

    // 2. GameBoy save_state / load_state to file and memory
    GameBoy gb;
    ASSERT_TRUE(load_program_into_gb(gb, dir, {
        0x3E, 0x10, // LD A, 0x10
        0x3C,       // INC A
        0x3C,       // INC A
        0x3C,       // INC A
    }));

    gb.cpu->step(); // A = 0x10, PC = 0x0102
    gb.mmu->write_byte(0xC050, 0x77);
    gb.mmu->write_byte(0xFF80, 0x88);

    std::string state_path = dir.file("save.state");
    ASSERT_EQ(gb.save_state(state_path), 0);

    // Mutate state by running more instructions and modifying memory
    gb.cpu->step();
    gb.cpu->step();
    gb.mmu->write_byte(0xC050, 0x00);
    gb.mmu->write_byte(0xFF80, 0x00);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x12);
    EXPECT_EQ(gb.cpu->get_pc(), 0x0104);

    // Restore from file
    ASSERT_EQ(gb.load_state(state_path), 0);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x10);
    EXPECT_EQ(gb.cpu->get_pc(), 0x0102);
    EXPECT_EQ(gb.mmu->read_byte(0xC050), 0x77);
    EXPECT_EQ(gb.mmu->read_byte(0xFF80), 0x88);

    EXPECT_EQ(gb.load_state(dir.file("missing.state")), -1);
}

TEST(RewinderTest, PushAndPopRestoresPreviousEmulatorStates) {
    TempDir dir("azayaka_rewind");
    GameBoy gb;
    ASSERT_TRUE(load_program_into_gb(gb, dir, {
        0x3E, 0x01, // LD A, 1
        0x3C,       // INC A -> 2
        0x3C,       // INC A -> 3
        0x3C,       // INC A -> 4
    }));

    Rewinder rewinder;
    rewinder.set_length(10.0f); // Enough for at least 2 RewindSeries

    // Frame 0: A = 1
    gb.cpu->step();
    rewinder.push(gb);

    // Frame 1: A = 2
    gb.cpu->step();
    gb.mmu->write_byte(0xC000, 0x22);
    rewinder.push(gb);

    // Frame 2: A = 3
    gb.cpu->step();
    gb.mmu->write_byte(0xC000, 0x33);
    rewinder.push(gb);

    EXPECT_GT(rewinder.get_memory_used(), 0u);
    EXPECT_TRUE(rewinder.has_frames_left());

    // Advance without pushing
    gb.cpu->step();
    EXPECT_EQ(gb.cpu->get_reg8('a'), 4);

    // Pop Frame 2 (A=3)
    rewinder.pop(gb);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 3);
    EXPECT_EQ(gb.mmu->read_byte(0xC000), 0x33);

    // Pop Frame 1 (A=2)
    rewinder.pop(gb);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 2);
    EXPECT_EQ(gb.mmu->read_byte(0xC000), 0x22);

    // Pop Frame 0 (A=1)
    rewinder.pop(gb);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 1);

    rewinder.clear();
    EXPECT_EQ(rewinder.get_memory_used(), 0u);
}

TEST(SettingsTest, DefaultsAndIniSaveLoadRoundTrip) {
    TempDir dir("azayaka_settings");
    Settings s;
    EXPECT_EQ(s.audio_sample_rate, 44100u);
    EXPECT_EQ(s.audio_buffer_size, 4096u);
    EXPECT_EQ(s.audio_master_volume, 100u);
    EXPECT_EQ(s.input1_a, "Z");
    EXPECT_TRUE(s.video_lock_aspect_ratio);
    EXPECT_TRUE(s.emu_sync_to_audio);

    s.audio_sample_rate = 48000;
    s.audio_master_volume = 80;
    s.bios_dmg_path = "/tmp/dmg.bin";
    s.input1_a = "K";
    s.video_lock_aspect_ratio = false;
    s.emu_rewind_length = 120;
    s.emu_sync_to_audio = false;

    std::string path = dir.file("settings.ini");
    ASSERT_EQ(s.save(path), 0);

    Settings loaded;
    ASSERT_EQ(loaded.load(path), 0);
    EXPECT_EQ(loaded.audio_sample_rate, 48000u);
    EXPECT_EQ(loaded.audio_master_volume, 80u);
    EXPECT_EQ(loaded.bios_dmg_path, "/tmp/dmg.bin");
    EXPECT_EQ(loaded.input1_a, "K");
    EXPECT_FALSE(loaded.video_lock_aspect_ratio);
    EXPECT_EQ(loaded.emu_rewind_length, 120u);
    EXPECT_FALSE(loaded.emu_sync_to_audio);

    EXPECT_EQ(loaded.load(dir.file("missing.ini")), -1);
}

TEST(MemoryDisassemblerTest, DisassemblesOneTwoThreeByteAndCbInstructions) {
    GameBoy gb;
    gb.mmu->write_byte(0xC000, 0x00);                         // nop
    gb.mmu->write_byte(0xC001, 0x3E); gb.mmu->write_byte(0xC002, 0x42); // ld a, $42
    gb.mmu->write_byte(0xC003, 0xC3); gb.mmu->write_byte(0xC004, 0x50); gb.mmu->write_byte(0xC005, 0x01); // jp $0150
    gb.mmu->write_byte(0xC006, 0xCB); gb.mmu->write_byte(0xC007, 0x7C); // bit 7, h
    gb.mmu->write_byte(0xC008, 0xE0); gb.mmu->write_byte(0xC009, 0x40); // ldh ($ff00+$40), a

    MemoryDisassembler dis;
    std::string instr;

    EXPECT_EQ(dis.disassemble_byte(gb.mmu, 0xC000, instr), 0);
    EXPECT_EQ(instr, "nop ");

    EXPECT_EQ(dis.disassemble_byte(gb.mmu, 0xC001, instr), 1);
    EXPECT_EQ(instr, "ld a, $42");

    EXPECT_EQ(dis.disassemble_byte(gb.mmu, 0xC003, instr), 2);
    EXPECT_EQ(instr, "jp $0150");

    EXPECT_EQ(dis.disassemble_byte(gb.mmu, 0xC006, instr), 1);
    EXPECT_EQ(instr, "bit 7, h");

    EXPECT_EQ(dis.disassemble_byte(gb.mmu, 0xC008, instr), 1);
    EXPECT_NE(instr.find("LCDC"), std::string::npos);
}

TEST(GameBoyTest, ResetReinitializesCpuIoAndPreservesSettings) {
    TempDir dir("azayaka_reset");

    class CountingAudioDriver : public AudioDriver {
    public:
        int start(unsigned int sr, unsigned int bs) override {
            sample_rate = sr;
            buffer_size = bs;
            return 0;
        }
        void stop() override {}
        void pause(bool) override {}
        void set_sync_to_audio(bool sync) override { sync_to_audio = sync; }
        void internal_add_sample(s16 left, s16 right) override {
            sample_count++;
            last_left = left;
            last_right = right;
        }
        int sample_count = 0;
        s16 last_left = 0;
        s16 last_right = 0;
    };

    GameBoy gb;
    ASSERT_TRUE(load_program_into_gb(gb, dir, {
        0x3E, 0x42, // LD A, 0x42
        0xEA, 0x00, 0xC0, // LD (0xC000), A
        0x3E, 0x00, // LD A, 0x00
        0xE0, 0x40, // LDH (0xFF40), A -> disable LCD
    }));
    gb.rom->set_save_enabled(false);

    Settings settings;
    settings.audio_channel1_volume = 0;
    settings.audio_channel2_volume = 0;
    settings.audio_channel3_volume = 0;
    settings.audio_channel4_volume = 0;
    gb.load_settings(settings);

    CountingAudioDriver driver;
    gb.bind_audio_driver(&driver);

    for (int i = 0; i < 4; i++)
        gb.cpu->step();

    EXPECT_EQ(gb.mmu->read_byte(0xC000), 0x42);
    EXPECT_EQ(gb.mmu->read_byte(0xFF40), 0x00);
    EXPECT_NE(gb.cpu->get_pc(), 0x0100);

    gb.reset();

    // CPU and IO registers are reinitialized via run_bios()
    EXPECT_EQ(gb.cpu->get_pc(), 0x0100);
    EXPECT_EQ(gb.cpu->get_sp(), 0xFFFE);
    EXPECT_EQ(gb.cpu->get_reg8('a'), 0x01);
    EXPECT_EQ(gb.mmu->read_byte(0xC000), 0x00);
    EXPECT_EQ(gb.mmu->read_byte(0xFF40), 0x91);
    EXPECT_FALSE(gb.rom->get_save_enabled());

    // Bound audio driver and channel volume settings survive reset
    const int prev_samples = driver.sample_count;
    for (int i = 0; i < 100; i++)
        gb.apu->tick();
    EXPECT_GT(driver.sample_count, prev_samples);
    // All channel volumes were 0 -> muted sample (-32 * 1024)
    EXPECT_EQ(driver.last_left, static_cast<s16>(-32 * 1024));
    EXPECT_EQ(driver.last_right, static_cast<s16>(-32 * 1024));
}
