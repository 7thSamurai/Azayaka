// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/defs.hpp"
#include "core/gameboy.hpp"
#include "core/gpu/gpu.hpp"
#include "core/input/input.hpp"
#include "core/input/joypad.hpp"
#include "core/memory/boot_rom.hpp"
#include "core/memory/dma.hpp"
#include "core/memory/gbc_reg.hpp"
#include "core/memory/hdma.hpp"
#include "core/memory/mmu.hpp"
#include "core/rom/rom.hpp"
#include "core/serial/serial.hpp"
#include "core/serial/serial_device.hpp"
#include "tests/test_helpers.hpp"

#include <vector>

using TestHelpers::TempDir;
using TestHelpers::make_rom_image;
using TestHelpers::write_binary_file;

namespace {

class LoopbackSerialDevice : public SerialDevice {
public:
    explicit LoopbackSerialDevice(byte response_byte) : response(response_byte) {}

    bool send() override {
        bool bit = (response & 0x80) != 0;
        response <<= 1;
        return bit;
    }

    void receive(bool bit) override {
        received = static_cast<byte>((received << 1) | (bit ? 1 : 0));
    }

    byte response;
    byte received = 0;
};

} // namespace

TEST(DmaTest, Transfers160BytesFromWramToOam) {
    GameBoy gb;
    gb.gbc_mode = false;

    for (int i = 0; i < 160; i++)
        gb.mmu->write_byte(0xC000 + i, static_cast<byte>((i * 3 + 1) & 0xFF));

    EXPECT_FALSE(gb.dma->is_transfering());
    gb.mmu->write_byte(0xFF46, 0xC0); // Source 0xC000
    EXPECT_EQ(gb.mmu->read_byte(0xFF46), 0xC0);

    // Transfer runs over 160*4 + 4 + 1 ticks
    for (int t = 0; t < 160 * 4 + 5; t++)
        gb.dma->tick();

    EXPECT_FALSE(gb.dma->is_transfering());
    for (int i = 0; i < 160; i++)
        EXPECT_EQ(gb.gpu->read(0xFE00 + i), static_cast<byte>((i * 3 + 1) & 0xFF));
}

TEST(HdmaTest, GbcGdmaAndHdmaAndDmgIgnored) {
    // DMG mode ignores writes and reads 0xFF
    GameBoy dmg;
    dmg.gbc_mode = false;
    dmg.mmu->write_byte(0xFF55, 0x00);
    EXPECT_EQ(dmg.mmu->read_byte(0xFF55), 0xFF);
    EXPECT_FALSE(dmg.hdma->is_copying());

    // GBC GDMA (2 blocks = 32 bytes from 0xC000 to 0x8000)
    GameBoy gbc;
    gbc.gbc_mode = true;
    for (int i = 0; i < 32; i++)
        gbc.mmu->write_byte(0xC000 + i, static_cast<byte>(0xA0 + i));

    gbc.mmu->write_byte(0xFF51, 0xC0);
    gbc.mmu->write_byte(0xFF52, 0x00);
    gbc.mmu->write_byte(0xFF53, 0x00);
    gbc.mmu->write_byte(0xFF54, 0x00);
    gbc.mmu->write_byte(0xFF55, 0x01); // GDMA, 2 blocks (value + 1)
    EXPECT_TRUE(gbc.hdma->is_copying());

    for (int i = 0; i < 32; i++)
        gbc.hdma->tick();

    EXPECT_FALSE(gbc.hdma->is_copying());
    EXPECT_EQ(gbc.mmu->read_byte(0xFF55), 0xFF);
    for (int i = 0; i < 32; i++)
        EXPECT_EQ(gbc.gpu->read(0x8000 + i), static_cast<byte>(0xA0 + i));

    // GBC HDMA (1 block per HBlank, plus abort via GDMA write)
    for (int i = 0; i < 32; i++)
        gbc.mmu->write_byte(0xC100 + i, static_cast<byte>(0x50 + i));

    gbc.mmu->write_byte(0xFF51, 0xC1);
    gbc.mmu->write_byte(0xFF52, 0x00);
    gbc.mmu->write_byte(0xFF53, 0x01);
    gbc.mmu->write_byte(0xFF54, 0x00);
    gbc.mmu->write_byte(0xFF55, BIT7 | 0x01); // HDMA, 2 blocks
    EXPECT_FALSE(gbc.hdma->is_copying());

    gbc.hdma->set_hblank();
    EXPECT_TRUE(gbc.hdma->is_copying());
    for (int i = 0; i < 16; i++)
        gbc.hdma->tick();
    EXPECT_FALSE(gbc.hdma->is_copying());
    EXPECT_EQ(gbc.mmu->read_byte(0xFF55), 0x00); // 1 block remaining, active (BIT7 == 0)

    for (int i = 0; i < 16; i++)
        EXPECT_EQ(gbc.gpu->read(0x8100 + i), static_cast<byte>(0x50 + i));
}

TEST(BootRomTest, MapsUntilFf50WriteAndRejectsInvalidSize) {
    TempDir dir("azayaka_boot");
    std::string bad_path = dir.file("bad_boot.bin");
    ASSERT_TRUE(write_binary_file(bad_path, std::vector<byte>(0x50, 0x00)));

    GameBoy gb;
    EXPECT_EQ(gb.boot_rom->load(bad_path), -1);

    // Load a valid 256-byte boot ROM + a 32KB game ROM
    std::vector<byte> boot(0x100, 0xEE);
    boot[0x00] = 0x31;
    std::string boot_path = dir.file("dmg_boot.bin");
    ASSERT_TRUE(write_binary_file(boot_path, boot));

    auto rom_bytes = make_rom_image(0x8000);
    rom_bytes[0x0000] = 0x42;
    std::string rom_path = dir.file("game.gb");
    ASSERT_TRUE(write_binary_file(rom_path, rom_bytes));

    std::string err;
    ASSERT_EQ(gb.load_rom_force_mode(rom_path, err, false), 0);
    gb.rom->set_save_enabled(false);
    ASSERT_EQ(gb.boot_rom->load(boot_path), 0);

    // Boot ROM is visible at 0x0000-0x00FF until 0xFF50 is written non-zero
    EXPECT_EQ(gb.mmu->read_byte(0x0000), 0x31);
    EXPECT_EQ(gb.mmu->read_byte(0x00FF), 0xEE);

    gb.mmu->write_byte(0xFF50, 0x01);
    EXPECT_EQ(gb.mmu->read_byte(0x0000), 0x42);
}

TEST(GbcRegTest, RegisterMaskingDmgVsGbc) {
    GameBoy gb;
    GbcReg reg(&gb);

    gb.gbc_mode = false;
    reg.write(0xFF6C, 0x01);
    reg.write(0xFF74, 0x55);
    EXPECT_EQ(reg.read(0xFF6C), 0xFF);
    EXPECT_EQ(reg.read(0xFF74), 0xFF);

    gb.gbc_mode = true;
    reg.write(0xFF6C, 0xFF);
    reg.write(0xFF72, 0x12);
    reg.write(0xFF73, 0x34);
    reg.write(0xFF74, 0x56);
    reg.write(0xFF75, 0xFF);

    EXPECT_EQ(reg.read(0xFF6C), 0xFF);
    EXPECT_EQ(reg.read(0xFF72), 0x12);
    EXPECT_EQ(reg.read(0xFF73), 0x34);
    EXPECT_EQ(reg.read(0xFF74), 0x56);
    EXPECT_EQ(reg.read(0xFF75), 0xFF);
    EXPECT_EQ(reg.read(0xFF76), 0x00);
    EXPECT_EQ(reg.read(0xFF77), 0x00);
}

TEST(JoypadTest, MatrixSelectionPressReleaseAndInterrupt) {
    GameBoy gb;

    // Select action buttons (column = 0x10 -> keys[0])
    gb.joypad->write(0xFF00, 0x10);
    EXPECT_EQ(gb.joypad->read(0xFF00), 0xCF);

    gb.joypad->on_key_event(Input::ButtonType_A, true);
    EXPECT_EQ(gb.joypad->read(0xFF00), 0xCE);

    gb.joypad->on_key_event(Input::ButtonType_A, false);
    EXPECT_EQ(gb.joypad->read(0xFF00), 0xCF);

    // Select direction buttons (column = 0x20 -> keys[1])
    gb.joypad->write(0xFF00, 0x20);
    gb.joypad->on_key_event(Input::ButtonType_Right, true);
    EXPECT_EQ(gb.joypad->read(0xFF00), 0xCE);
    gb.joypad->on_key_event(Input::ButtonType_Right, false);
    EXPECT_EQ(gb.joypad->read(0xFF00), 0xCF);

    // Unselected columns read 0xCF
    gb.joypad->write(0xFF00, 0x30);
    EXPECT_EQ(gb.joypad->read(0xFF00), 0xCF);

    // Pressing button with column=0x20 triggers INT60 (BIT4)
    gb.mmu->set_interrupt_flags(0);
    gb.joypad->write(0xFF00, 0x20);
    gb.joypad->on_key_event(Input::ButtonType_A, true);
    EXPECT_NE(gb.mmu->get_interrupt_flags() & BIT4, 0);
}

TEST(SerialTest, InternalClockTransferAndTwoGameBoyLinkExchange) {
    GameBoy gb;
    gb.gbc_mode = false;
    LoopbackSerialDevice peer(0x3C);
    gb.bind_serial_device(&peer);

    gb.serial->write(0xFF01, 0xA5);
    gb.serial->write(0xFF02, 0x81); // Start + internal clock (512 ticks/bit)

    for (int i = 0; i < 8 * 512; i++)
        gb.serial->tick();

    EXPECT_EQ(peer.received, 0xA5);
    EXPECT_EQ(gb.serial->read(0xFF01), 0x3C);
    EXPECT_EQ(gb.serial->read(0xFF02) & BIT7, 0);
    EXPECT_NE(gb.mmu->get_interrupt_flags() & BIT3, 0);

    // Link two GameBoys together
    GameBoy gb1, gb2;
    gb1.gbc_mode = false;
    gb2.gbc_mode = false;
    gb1.connect_gameboy_link(gb2);

    gb1.serial->write(0xFF01, 0xD2);
    gb2.serial->write(0xFF01, 0x4B);
    gb2.serial->write(0xFF02, 0x80); // External clock ready
    gb1.serial->write(0xFF02, 0x81); // Internal clock master

    for (int i = 0; i < 8 * 512; i++) {
        gb1.serial->tick();
        gb2.serial->tick();
    }

    EXPECT_EQ(gb1.serial->read(0xFF01), 0x4B);
    EXPECT_EQ(gb2.serial->read(0xFF01), 0xD2);
    EXPECT_NE(gb1.mmu->get_interrupt_flags() & BIT3, 0);
    EXPECT_NE(gb2.mmu->get_interrupt_flags() & BIT3, 0);
}
