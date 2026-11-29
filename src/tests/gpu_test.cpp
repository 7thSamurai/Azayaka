// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/defs.hpp"
#include "core/gameboy.hpp"
#include "core/gpu/color_palette.hpp"
#include "core/gpu/dmg_palette.hpp"
#include "core/gpu/gpu.hpp"
#include "core/gpu/lcdc.hpp"
#include "core/gpu/sprite.hpp"
#include "core/gpu/tile_attribute.hpp"
#include "core/memory/mmu.hpp"
#include "core/state.hpp"

namespace {

void tick_gpu(Gpu *gpu, int ticks) {
    for (int i = 0; i < ticks; i++)
        gpu->tick();
}

} // namespace

TEST(LcdcTest, FlagsAndStateRoundTrip) {
    Lcdc lcdc;
    lcdc.write(0xFF40, 0xFF);
    EXPECT_EQ(lcdc.read(0xFF40), 0xFF);
    EXPECT_TRUE(lcdc.background_on());
    EXPECT_TRUE(lcdc.sprite_on());
    EXPECT_EQ(lcdc.sprite_size(), 16);
    EXPECT_EQ(lcdc.background_map(), 0x0400);
    EXPECT_TRUE(lcdc.background_tile());
    EXPECT_TRUE(lcdc.window_on());
    EXPECT_EQ(lcdc.window_map(), 0x0400);
    EXPECT_TRUE(lcdc.lcd_on());

    lcdc.write(0xFF40, 0x00);
    EXPECT_FALSE(lcdc.background_on());
    EXPECT_FALSE(lcdc.sprite_on());
    EXPECT_EQ(lcdc.sprite_size(), 8);
    EXPECT_EQ(lcdc.background_map(), 0x0000);
    EXPECT_FALSE(lcdc.background_tile());
    EXPECT_FALSE(lcdc.window_on());
    EXPECT_EQ(lcdc.window_map(), 0x0000);
    EXPECT_FALSE(lcdc.lcd_on());

    lcdc.write(0xFF40, 0x91);
    State_Memory mem;
    lcdc.save_state(mem);
    lcdc.write(0xFF40, 0x00);
    lcdc.load_state(mem);
    EXPECT_EQ(lcdc.read(0xFF40), 0x91);
}

TEST(DmgPaletteTest, MapsTwoBitShadeIndicesToColors) {
    DmgPalette pal;
    // 0b11_10_01_00 = 0xE4 -> idx0=0(white), idx1=1(light grey), idx2=2(dark grey), idx3=3(black)
    pal.set_palette(0xE4);
    EXPECT_EQ(pal.get_palette(), 0xE4);
    EXPECT_EQ(pal[0], Color(0xFF, 0xFF, 0xFF, 0xFF));
    EXPECT_EQ(pal[1], Color(0xC0, 0xC0, 0xC0, 0xFF));
    EXPECT_EQ(pal[2], Color(0x60, 0x60, 0x60, 0xFF));
    EXPECT_EQ(pal[3], Color(0x00, 0x00, 0x00, 0xFF));
}

TEST(ColorPaletteTest, AutoIncrementAndRgb555Conversion) {
    ColorPalette pal;
    // Write palette 0, color 1 (bytes at index 2 and 3) with auto-increment enabled
    pal.set_index(BIT7 | 0x02);
    EXPECT_EQ(pal.get_index(), BIT7 | 0x02);

    // Pure red (r=31, g=0, b=0) -> 0x001F -> low=0x1F, high=0x00
    pal.set_palette(0x1F);
    EXPECT_EQ(pal.get_index(), BIT7 | 0x03);
    pal.set_palette(0x00);
    EXPECT_EQ(pal.get_index(), BIT7 | 0x04);

    EXPECT_EQ(pal[0][1].r, 31 << 3);
    EXPECT_EQ(pal[0][1].g, 0);
    EXPECT_EQ(pal[0][1].b, 0);

    // Read back low and high bytes without auto-increment
    pal.set_index(0x02);
    EXPECT_EQ(pal.get_palette(), 0x1F);
    pal.set_index(0x03);
    EXPECT_EQ(pal.get_palette(), 0x00);
}

TEST(SpriteTest, CoordinatesAndAttributeFlags) {
    Sprite s;
    s.write_byte(0, 32); // Y = 32 -> screen Y = 16
    s.write_byte(1, 24); // X = 24 -> screen X = 16
    s.write_byte(2, 0x42);
    s.write_byte(3, BIT7 | BIT6 | BIT5 | BIT4 | BIT3 | 0x05);

    EXPECT_EQ(s.read_byte(0), 32);
    EXPECT_EQ(s.read_byte(1), 24);
    EXPECT_EQ(s.read_byte(2), 0x42);
    EXPECT_EQ(s.read_byte(3), 0xFD);

    EXPECT_EQ(s.get_y(), 16);
    EXPECT_EQ(s.get_x(), 16);
    EXPECT_EQ(s.get_tile(), 0x42);
    EXPECT_TRUE(s.priority());
    EXPECT_TRUE(s.y_flip());
    EXPECT_TRUE(s.x_flip());
    EXPECT_TRUE(s.dmg_palette());
    EXPECT_EQ(s.color_vram(), 1);
    EXPECT_EQ(s.color_palette(), 5);
}

TEST(TileAttributeTest, DecodesAllGbcAttributeFields) {
    TileAttribute attr;
    attr.write_byte(BIT7 | BIT6 | BIT5 | BIT3 | 0x06);
    EXPECT_EQ(attr.read_byte(), 0xEE);
    EXPECT_EQ(attr.pal_num(), 6);
    EXPECT_EQ(attr.vbank(), 1);
    EXPECT_TRUE(attr.x_flip());
    EXPECT_TRUE(attr.y_flip());
    EXPECT_TRUE(attr.priority());
}

TEST(GpuTest, LcdOffRefreshesEveryFrameAndModesTransitionOnLcdOn) {
    GameBoy gb;
    gb.gbc_mode = false;

    // LCD off: needs_refresh triggers at 70224 ticks
    EXPECT_FALSE(gb.gpu->needs_refresh());
    tick_gpu(gb.gpu, 70223);
    EXPECT_FALSE(gb.gpu->needs_refresh());
    gb.gpu->tick();
    EXPECT_TRUE(gb.gpu->needs_refresh());
    gb.gpu->clear_refresh();

    // Enable LCD + LYC interrupt on LY=2
    gb.gpu->write(0xFF45, 0x02); // LYC = 2
    gb.gpu->write(0xFF41, BIT6); // LYC=LY STAT interrupt enable
    gb.gpu->write(0xFF40, 0x91); // LCD on, BG on, 0x8000 tiles

    // First line after LCD on starts in Mode_HBlank for 80 ticks, then enters Mode_Vram (mode 3)
    tick_gpu(gb.gpu, 79);
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 0);
    gb.gpu->tick();
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 3);
    // VRAM is inaccessible during Mode_Vram
    EXPECT_EQ(gb.gpu->read(0x8000), 0xFF);

    // 172 ticks -> Mode_HBlank (mode 0)
    tick_gpu(gb.gpu, 172);
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 0);
    EXPECT_NE(gb.gpu->read(0x8000), 0xFF);

    // Complete line 0 (200 ticks remaining of 452) -> LY=1, OAM read locked, STAT mode 0 for 4 ticks
    tick_gpu(gb.gpu, 200);
    EXPECT_EQ(gb.gpu->read(0xFF44), 1);
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 0);
    EXPECT_EQ(gb.gpu->read(0xFE00), 0xFF);

    // After 4 ticks -> STAT enters Mode_Oam (mode 2)
    tick_gpu(gb.gpu, 4);
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 2);
    // OAM is inaccessible during Mode_Oam
    EXPECT_EQ(gb.gpu->read(0xFE00), 0xFF);

    // Complete line 1 (452 remaining ticks of 456) -> LY=2; after 4 ticks STAT enters Mode_Oam & LYC triggers
    tick_gpu(gb.gpu, 452);
    EXPECT_EQ(gb.gpu->read(0xFF44), 2);
    tick_gpu(gb.gpu, 4);
    EXPECT_NE(gb.gpu->read(0xFF41) & BIT2, 0);
    EXPECT_NE(gb.mmu->get_interrupt_flags() & BIT1, 0);
}

TEST(GpuTest, GbcVramBankingAndDmgTileRendering) {
    GameBoy gb;
    gb.gbc_mode = true;

    // Test GBC VRAM bank 0 vs bank 1 isolation while LCD is off
    gb.gpu->write(0xFF4F, 0x00);
    gb.gpu->write(0x8000, 0xAA);
    gb.gpu->write(0x9800, 0x12);

    gb.gpu->write(0xFF4F, 0x01);
    EXPECT_EQ(gb.gpu->read(0xFF4F), 0xFF);
    gb.gpu->write(0x8000, 0x55);
    gb.gpu->write(0x9800, 0x07); // TileAttribute in bank 1

    gb.gpu->write(0xFF4F, 0x00);
    EXPECT_EQ(gb.gpu->read(0xFF4F), 0xFE);
    EXPECT_EQ(gb.gpu->read(0x8000), 0xAA);
    EXPECT_EQ(gb.gpu->read(0x9800), 0x12);

    gb.gpu->write(0xFF4F, 0x01);
    EXPECT_EQ(gb.gpu->read(0x8000), 0x55);
    EXPECT_EQ(gb.gpu->read(0x9800), 0x07);

    // Test DMG scanline 0 pixel rendering: tile 1 filled with color index 3 (0xFF, 0xFF)
    GameBoy dmg_gb;
    dmg_gb.gbc_mode = false;
    dmg_gb.gpu->write(0xFF47, 0xE4); // BGP: 0=white, 1=light grey, 2=dark grey, 3=black
    for (int row = 0; row < 16; row++)
        dmg_gb.gpu->write(0x8010 + row, 0xFF);
    dmg_gb.gpu->write(0x9800, 0x01); // Top-left tile = tile 1

    // Turn LCD on (0x91 = LCD on, BG unsigned 0x8000, BG map 0x9800, BG on)
    dmg_gb.gpu->write(0xFF40, 0x91);
    // Run scanline 0 through Mode_Vram completion (80 + 172 ticks)
    tick_gpu(dmg_gb.gpu, 80 + 172);

    const Color *fb = dmg_gb.get_screen_buffer();
    for (int x = 0; x < 8; x++)
        EXPECT_EQ(fb[x], Color(0x00, 0x00, 0x00, 0xFF));
    // Tile 0 (next 8 pixels) is color index 0 -> white
    for (int x = 8; x < 16; x++)
        EXPECT_EQ(fb[x], Color(0xFF, 0xFF, 0xFF, 0xFF));
}

TEST(GpuTest, Mode3DurationAccountsForScxAndSpritePenalties) {
    GameBoy gb;
    gb.gbc_mode = false;

    // Place one sprite on scanline 1 (OAM Y = 16 + 1 = 17, OAM X = 0 -> pos = 0 + 3 = 3 -> +6 + 2 ticks)
    gb.gpu->write(0xFE00, 17);
    gb.gpu->write(0xFE01, 0);
    gb.gpu->write(0xFF43, 3); // SCX & 7 == 3 -> +3 ticks
    gb.gpu->write(0xFF40, 0x93); // LCD on, OBJ on, BG on

    // Finish line 0 (452 ticks) -> line 1 starts
    tick_gpu(gb.gpu, 452);
    EXPECT_EQ(gb.gpu->read(0xFF44), 1);

    // Mode 2 starts at tick 4, Mode 3 STAT starts at tick 84; duration = 172 + 3 + 8 = 183 -> mode3_end = 81 + 183 = 264
    tick_gpu(gb.gpu, 263);
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 3);
    gb.gpu->tick();
    EXPECT_EQ(gb.gpu->read(0xFF41) & 0x03, 0);
}
