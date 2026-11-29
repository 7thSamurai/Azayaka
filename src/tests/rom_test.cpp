// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/defs.hpp"
#include "core/gameboy.hpp"
#include "core/rom/cart.hpp"
#include "core/rom/rom.hpp"
#include "core/rom/rtc.hpp"
#include "tests/test_helpers.hpp"

#include <string>
#include <vector>

using TestHelpers::TempDir;
using TestHelpers::make_rom_image;
using TestHelpers::write_binary_file;

namespace {

// Helper to create a ROM with distinct marker bytes at the start of each 16KB bank
// (preserving the header in bank 0)
std::vector<byte> make_banked_rom(
    unsigned int num_banks,
    byte cart_type,
    byte rom_size_code,
    byte ram_size_code = 0x03
) {
    std::vector<byte> rom = make_rom_image(num_banks * 0x4000, cart_type, rom_size_code, ram_size_code);
    for (unsigned int b = 0; b < num_banks; b++) {
        // Put bank marker at offset 0x0000 of bank >= 1, and at 0x0160 of every bank
        if (b >= 1)
            rom[b * 0x4000 + 0x0000] = static_cast<byte>(b & 0xFF);
        rom[b * 0x4000 + 0x0160] = static_cast<byte>(b & 0xFF);
        rom[b * 0x4000 + 0x0161] = static_cast<byte>((b >> 8) & 0xFF);
    }
    return rom;
}

} // namespace

TEST(RomTest, HeaderParsingAndValidationErrors) {
    TempDir dir("azayaka_rom_hdr");
    GameBoy gb;
    std::string error;

    // Missing file
    EXPECT_LT(gb.rom->load_rom(dir.file("missing.gb"), error), 0);
    EXPECT_FALSE(error.empty());

    // File too small (< 0x14F)
    std::string tiny_path = dir.file("tiny.gb");
    ASSERT_TRUE(write_binary_file(tiny_path, std::vector<byte>(0x100, 0x00)));
    EXPECT_LT(gb.rom->load_rom(tiny_path, error), 0);

    // Unknown cart type
    auto bad_type = make_rom_image(0x8000, 0xEE, 0x00, 0x00);
    std::string bad_type_path = dir.file("badtype.gb");
    ASSERT_TRUE(write_binary_file(bad_type_path, bad_type));
    EXPECT_LT(gb.rom->load_rom(bad_type_path, error), 0);

    // Valid GBC + SGB + MBC3+TIMER+RAM+BATT header
    auto rom = make_rom_image(0x8000, 0x10, 0x00, 0x03, true, "POKEMON_TST");
    rom[0x0144] = '0';
    rom[0x0145] = '1';
    rom[0x0146] = 0x03; // SGB
    rom[0x014A] = 0x01; // Non-Japanese
    rom[0x014B] = 0x33; // New licensee code
    rom[0x014C] = 0x02; // Version

    // Recompute header checksum
    byte checksum = 0;
    for (int i = 0x0134; i <= 0x014C; i++)
        checksum = static_cast<byte>(checksum - rom[i] - 1);
    rom[0x014D] = checksum;

    std::string valid_path = dir.file("valid.gbc");
    ASSERT_TRUE(write_binary_file(valid_path, rom));
    ASSERT_EQ(gb.rom->load_rom(valid_path, error), 0);
    gb.rom->set_save_enabled(false);

    EXPECT_EQ(gb.rom->get_rom_name(), "POKEMON_TST");
    EXPECT_EQ(gb.rom->get_rom_type(), "MBC3+TIMER+RAM+BATT");
    EXPECT_EQ(gb.rom->get_rom_size(), "32 KB");
    EXPECT_EQ(gb.rom->get_ram_size(), "32 KB");
    EXPECT_EQ(gb.rom->get_checksum(), "Passed");
    EXPECT_TRUE(gb.rom->get_logo_match());
    EXPECT_TRUE(gb.rom->is_gbc());
    EXPECT_TRUE(gb.rom->is_sgb());
    EXPECT_EQ(gb.rom->get_version(), 2);
    EXPECT_EQ(gb.rom->get_des(), "Non-Japanese");
    EXPECT_EQ(gb.rom->get_licensee_code(), "01");
    EXPECT_TRUE(gb.rom->is_mbc());
    EXPECT_TRUE(gb.rom->has_bat());
    EXPECT_TRUE(gb.rom->has_rtc());
    EXPECT_FALSE(gb.rom->has_rumble());
}

TEST(RomTest, PlainCartReadWriteAndUsageTracking) {
    TempDir dir("azayaka_plain");
    auto rom_bytes = make_rom_image(0x8000, 0x00, 0x00, 0x00);
    rom_bytes[0x0150] = 0xEA;
    rom_bytes[0x4000] = 0x55;
    rom_bytes[0x4001] = 0xAA;

    std::string path = dir.file("plain.gb");
    ASSERT_TRUE(write_binary_file(path, rom_bytes));

    GameBoy gb;
    std::string err;
    ASSERT_EQ(gb.rom->load_rom(path, err), 0);
    gb.rom->set_save_enabled(false);

    EXPECT_FALSE(gb.rom->is_mbc());
    EXPECT_EQ(gb.rom->read_instruction(0x0150), 0xEA);
    EXPECT_EQ(gb.rom->read_operand(0x4000), 0x55);
    EXPECT_EQ(gb.rom->read(0x4001), 0xAA);

    EXPECT_EQ(gb.rom->get_rom_usage(0x0150), Cart::UsageType_InstrStart);
    EXPECT_EQ(gb.rom->get_rom_usage(0x4000), Cart::UsageType_Instr);
    EXPECT_EQ(gb.rom->get_rom_usage(0x4001), Cart::UsageType_Data);

    // 8KB External RAM
    gb.rom->write(0xA000, 0x42);
    gb.rom->write(0xBFFF, 0x99);
    EXPECT_EQ(gb.rom->read(0xA000), 0x42);
    EXPECT_EQ(gb.rom->read(0xBFFF), 0x99);
}

TEST(Mbc1Test, RomAndRamBankingAndModeSwitching) {
    TempDir dir("azayaka_mbc1");
    // 64 banks = 1MB (code 0x05), 32KB RAM = 4 banks (code 0x03), type 0x02 (MBC1+RAM)
    auto rom_bytes = make_banked_rom(64, 0x02, 0x05, 0x03);
    std::string path = dir.file("mbc1.gb");
    ASSERT_TRUE(write_binary_file(path, rom_bytes));

    GameBoy gb;
    std::string err;
    ASSERT_EQ(gb.rom->load_rom(path, err), 0);
    gb.rom->set_save_enabled(false);

    EXPECT_TRUE(gb.rom->is_mbc1());
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 1);
    EXPECT_FALSE(gb.rom->get_mbc_ram_on());
    EXPECT_EQ(gb.rom->read(0x4160), 1);

    // Writing 0x00 to ROM bank register selects bank 1
    gb.rom->write(0x2000, 0x00);
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 1);
    EXPECT_EQ(gb.rom->read(0x4160), 1);

    // Select bank 5
    gb.rom->write(0x2000, 0x05);
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 5);
    EXPECT_EQ(gb.rom->read(0x4160), 5);

    // Set upper 2 bits (hi_bank = 1 -> bank 0x20 | 5 = 37)
    gb.rom->write(0x4000, 0x01);
    EXPECT_EQ(gb.rom->read(0x4160), 37);

    // In mode 0 (ROM mode), 0x0000-0x3FFF always reads bank 0
    EXPECT_EQ(gb.rom->read(0x0160), 0);

    // Enable mode 1 (RAM / advanced banking mode): 0x0000-0x3FFF reads bank 0x20 (32)
    gb.rom->write(0x6000, 0x01);
    EXPECT_TRUE(gb.rom->get_mbc1_mode());
    EXPECT_EQ(gb.rom->read(0x0160), 32);

    // Disabled RAM returns 0xFF
    EXPECT_EQ(gb.rom->read(0xA000), 0xFF);

    // Enable RAM and test banking across RAM banks 0 and 1
    gb.rom->write(0x0000, 0x0A);
    EXPECT_TRUE(gb.rom->get_mbc_ram_on());

    gb.rom->write(0x4000, 0x00);
    gb.rom->write(0xA000, 0x11);
    gb.rom->write(0x4000, 0x02);
    EXPECT_EQ(gb.rom->get_mbc_ram_bank(), 2);
    gb.rom->write(0xA000, 0x22);

    gb.rom->write(0x4000, 0x00);
    EXPECT_EQ(gb.rom->read(0xA000), 0x11);
    gb.rom->write(0x4000, 0x02);
    EXPECT_EQ(gb.rom->read(0xA000), 0x22);
}

TEST(Mbc1Test, MulticartUses4BitBankShift) {
    TempDir dir("azayaka_mbc1m");
    // 64 banks = 1MB (4 x 256KB games at banks 0, 16, 32, 48)
    auto rom_bytes = make_banked_rom(64, 0x01, 0x05, 0x00);
    // Copy Nintendo logo into bank 16 (0x40000) so check_multicart() detects multicart
    for (int addr = 0x0104; addr <= 0x0133; addr++)
        rom_bytes[0x40000 + addr] = rom_bytes[addr];

    std::string path = dir.file("mbc1m.gb");
    ASSERT_TRUE(write_binary_file(path, rom_bytes));

    GameBoy gb;
    std::string err;
    ASSERT_EQ(gb.rom->load_rom(path, err), 0);
    gb.rom->set_save_enabled(false);

    // In multicart mode, hi_bank shifts by 4 instead of 5 (hi_bank=1, rom_bank=3 -> bank 19)
    gb.rom->write(0x2000, 0x03);
    gb.rom->write(0x4000, 0x01);
    EXPECT_EQ(gb.rom->read(0x4160), 19);
}

TEST(Mbc2Test, FourBitRamAndBit8RomBankSelection) {
    TempDir dir("azayaka_mbc2");
    // 16 banks = 256KB (code 0x03), type 0x05 (MBC2)
    auto rom_bytes = make_banked_rom(16, 0x05, 0x03, 0x00);
    std::string path = dir.file("mbc2.gb");
    ASSERT_TRUE(write_binary_file(path, rom_bytes));

    GameBoy gb;
    std::string err;
    ASSERT_EQ(gb.rom->load_rom(path, err), 0);
    gb.rom->set_save_enabled(false);

    // Bit 8 == 1 selects ROM bank (0 maps to 1)
    gb.rom->write(0x2100, 0x00);
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 1);
    gb.rom->write(0x2100, 0x07);
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 7);
    EXPECT_EQ(gb.rom->read(0x4160), 7);

    // Bit 8 == 0 controls RAM enable
    EXPECT_EQ(gb.rom->read(0xA000), 0xFF);
    gb.rom->write(0x0000, 0x0A);
    EXPECT_TRUE(gb.rom->get_mbc_ram_on());

    // Only lower 4 bits stored; upper 4 bits read back as 1 (| 0xF0); 512-byte mirror
    gb.rom->write(0xA005, 0xAB);
    EXPECT_EQ(gb.rom->read(0xA005), 0xFB);
    EXPECT_EQ(gb.rom->read(0xA205), 0xFB);
}

TEST(Mbc3Test, RomRamBankingAndRtcRegisters) {
    TempDir dir("azayaka_mbc3");
    // 128 banks = 2MB (code 0x06), 32KB RAM (code 0x03), type 0x10 (MBC3+TIMER+RAM+BATT)
    auto rom_bytes = make_banked_rom(128, 0x10, 0x06, 0x03);
    std::string path = dir.file("mbc3.gb");
    ASSERT_TRUE(write_binary_file(path, rom_bytes));

    GameBoy gb;
    std::string err;
    ASSERT_EQ(gb.rom->load_rom(path, err), 0);
    gb.rom->set_save_enabled(false);

    // ROM bank 0 -> 1, bank 0x55 -> 0x55
    gb.rom->write(0x2000, 0x00);
    EXPECT_EQ(gb.rom->read(0x4160), 1);
    gb.rom->write(0x2000, 0x55);
    EXPECT_EQ(gb.rom->read(0x4160), 0x55);

    // RAM banking
    gb.rom->write(0x0000, 0x0A);
    gb.rom->write(0x4000, 0x01);
    gb.rom->write(0xA010, 0xC3);
    gb.rom->write(0x4000, 0x02);
    gb.rom->write(0xA010, 0x3C);
    gb.rom->write(0x4000, 0x01);
    EXPECT_EQ(gb.rom->read(0xA010), 0xC3);

    // RTC halt, set registers, latch, and read back
    gb.rom->write(0x4000, 0x0C); // Day high / control
    gb.rom->write(0xA000, BIT6); // Halt RTC

    gb.rom->write(0x4000, 0x08);
    gb.rom->write(0xA000, 42); // Seconds = 42
    gb.rom->write(0x4000, 0x09);
    gb.rom->write(0xA000, 17); // Minutes = 17
    gb.rom->write(0x4000, 0x0A);
    gb.rom->write(0xA000, 9);  // Hours = 9

    // Latch 0 -> 1
    gb.rom->write(0x6000, 0x00);
    gb.rom->write(0x6000, 0x01);

    gb.rom->write(0x4000, 0x08);
    EXPECT_EQ(gb.rom->read(0xA000), 42);
    gb.rom->write(0x4000, 0x09);
    EXPECT_EQ(gb.rom->read(0xA000), 17);
    gb.rom->write(0x4000, 0x0A);
    EXPECT_EQ(gb.rom->read(0xA000), 9);
}

TEST(Mbc5Test, NineBitRomBankIncludingZeroAndRamBanking) {
    TempDir dir("azayaka_mbc5");
    // 512 banks = 8MB (code 0x08 -> (32KB << 8) = 8MB), 128KB RAM (code 0x04), type 0x1B
    auto rom_bytes = make_banked_rom(512, 0x1B, 0x08, 0x04);
    std::string path = dir.file("mbc5.gbc");
    ASSERT_TRUE(write_binary_file(path, rom_bytes));

    GameBoy gb;
    std::string err;
    ASSERT_EQ(gb.rom->load_rom(path, err), 0);
    gb.rom->set_save_enabled(false);

    // Unlike MBC1/2/3, writing 0x00 to MBC5 selects bank 0 at 0x4000-0x7FFF
    gb.rom->write(0x2000, 0x00);
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 0);
    EXPECT_EQ(gb.rom->read(0x4160), 0);

    // Select bank 0x12A (low=0x2A, high bit=1)
    gb.rom->write(0x2000, 0x2A);
    gb.rom->write(0x3000, 0x01);
    EXPECT_EQ(gb.rom->get_mbc_rom_bank(), 0x12A);
    EXPECT_EQ(gb.rom->read(0x4160), 0x2A);
    EXPECT_EQ(gb.rom->read(0x4161), 0x01);

    // Enable RAM and test bank 15
    EXPECT_EQ(gb.rom->read(0xA000), 0xFF);
    gb.rom->write(0x0000, 0x0A);
    gb.rom->write(0x4000, 0x0F);
    gb.rom->write(0xA000, 0x88);
    gb.rom->write(0x4000, 0x00);
    gb.rom->write(0xA000, 0x11);
    gb.rom->write(0x4000, 0x0F);
    EXPECT_EQ(gb.rom->read(0xA000), 0x88);
}

TEST(RtcTest, LatchHaltOverflowAndSaveLoad) {
    TempDir dir("azayaka_rtc");
    Rtc rtc;

    // Set day-high bit while running, then halt and set day-low/hours/min/sec
    rtc.set_reg(0x0C, BIT0);
    rtc.set_reg(0x0C, BIT0 | BIT6);
    rtc.set_reg(0x0B, 0xAB);
    rtc.set_reg(0x0A, 12);
    rtc.set_reg(0x09, 34);
    rtc.set_reg(0x08, 10);

    rtc.latch(0);
    rtc.latch(1);
    EXPECT_EQ(rtc.get_reg(0x08), 10);
    EXPECT_EQ(rtc.get_reg(0x09), 34);
    EXPECT_EQ(rtc.get_reg(0x0A), 12);
    EXPECT_EQ(rtc.get_reg(0x0B), 0xAB);
    EXPECT_EQ(rtc.get_reg(0x0C) & BIT6, BIT6);

    // Save and reload from file
    std::string rtc_path = dir.file("test.rtc");
    ASSERT_EQ(rtc.save(rtc_path), 0);

    Rtc loaded;
    ASSERT_EQ(loaded.load(rtc_path), 0);
    loaded.latch(0);
    loaded.latch(1);
    EXPECT_EQ(loaded.get_reg(0x09), 34);
    EXPECT_EQ(loaded.get_reg(0x0A), 12);
    EXPECT_EQ(loaded.get_reg(0x0B), 0xAB);

    EXPECT_EQ(loaded.load(dir.file("missing.rtc")), -1);
}
