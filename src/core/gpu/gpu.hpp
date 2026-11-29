// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"
#include "core/types.hpp"
#include "core/defs.hpp"
#include "core/gpu/dmg_palette.hpp"
#include "core/gpu/color_palette.hpp"
#include "core/gpu/lcdc.hpp"
#include "core/gpu/tile_attribute.hpp"
#include "core/gpu/sprite.hpp"

class State;

class Gpu : public Component
{
public:
    Gpu(GameBoy *gb);
    ~Gpu();

    bool needs_refresh() const;
    void clear_refresh();

    void set_render_enabled(bool render_enabled);

    const Color *get_screen_buffer() const;

    byte read(word address) override;
    void write(word address, byte value) override;

    void write_oam (word address, byte value);
    void write_vram(word address, byte value);

    void write_lcdc(byte value);

    void tick();

    void corrupt_oam_read();
    void corrupt_oam_write();
    void corrupt_oam_read_inc_dec();

    void save_state(State &state);
    void load_state(State &state);

private:
    enum Mode {
        Mode_HBlank = 0,
        Mode_VBlank = 1,
        Mode_Oam    = 2,
        Mode_Vram   = 3
    };

    unsigned int compute_mode3_duration() const;

    void check_lyc();
    void check_stat_intr(bool vblank_trigger=0, bool oam_trigger=0, bool hblank_trigger=0);

    void render_background_scanline();
    void render_window_scanline();
    void render_sprite_scanline();

    inline void set_mode(Mode mode);

    bool can_get_vram() const;
    bool can_write_vram() const;
    bool can_get_oam () const;
    bool can_write_oam() const;
    bool can_get_color_palettes() const;

    bool can_corrupt_oam(int &row) const;
    word read_oam_word(int row, int word_idx) const;
    void write_oam_word(int row, int word_idx, word value);
    void corrupt_oam_row(bool is_write);

    Color *screen_buffer;
    bool refresh_screen;
    bool render_enabled;
    bool lcd_first_line;

    byte scan_line_row[160];
    bool scan_line_row_priority[160];

    Sprite *obj_scanline[10];

    Mode gpu_mode;

    unsigned int timer, off_clock;
    unsigned int mode3_irq_tick, mode3_end;

    byte window_y, window_x;
    byte window_counter;

    // GPU registers
    byte scroll_x;
    byte scroll_y;
    byte scan_line;
    byte ly_compare;
    byte lcdc_stat;
    bool stat_intr;

    byte vbk; // VRAM Bank

    byte *tile_set[2];

    byte *background_map;
    TileAttribute *tile_attributes;

    Lcdc lcdc;

    DmgPalette dmg_palette;
    DmgPalette dmg_sprite_palettes[2];

    ColorPalette color_palette;
    ColorPalette color_sprite_palette;

    Sprite sprites[40];
};
