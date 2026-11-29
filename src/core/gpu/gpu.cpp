// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/gpu/gpu.hpp"
#include "core/gameboy.hpp"
#include "core/cpu/cpu.hpp"
#include "core/memory/dma.hpp"
#include "core/memory/hdma.hpp"
#include "core/state.hpp"
#include "common/logger.hpp"
#include "common/string_utils.hpp"

Gpu::Gpu(GameBoy *gb) : Component(gb) {
    screen_buffer = new Color[160*144];
    refresh_screen = 0;
    render_enabled = true;
    lcd_first_line = false;

    tile_set[0] = new byte[0x1800];
    tile_set[1] = new byte[0x1800];

    background_map = new byte[0x800];
    tile_attributes = new TileAttribute[0x800];

    gpu_mode = Mode_HBlank;

    window_y = 0;
    window_x = 0;
    window_counter = 0;

    scroll_x   = 0;
    scroll_y   = 0;
    scan_line  = 0;
    ly_compare = 0;
    lcdc_stat  = 0;
    stat_intr  = 0;

    vbk = 0;

    timer     = 0;
    off_clock = 0;
    mode3_irq_tick = 252;
    mode3_end      = 253;

    std::fill(tile_set[0], tile_set[0] + 0x1800, 0x00);
    std::fill(tile_set[1], tile_set[1] + 0x1800, 0x00);
    std::fill(background_map, background_map + 0x800, 0x00);

    std::fill(screen_buffer, screen_buffer + 160*144, Color{255, 255, 255, 255});
}

Gpu::~Gpu() {
    delete[] screen_buffer;

    delete[] tile_set[0];
    delete[] tile_set[1];

    delete[] background_map;
    delete[] tile_attributes;
}

bool Gpu::needs_refresh() const {
    return refresh_screen;
}

void Gpu::clear_refresh() {
    refresh_screen = 0;
}

void Gpu::set_render_enabled(bool render_enabled) {
    this->render_enabled = render_enabled;
}

const Color *Gpu::get_screen_buffer() const {
    return screen_buffer;
}

byte Gpu::read(word address) {
    if (address >= 0x8000 && address <= 0x97FF)
        return can_get_vram() ? tile_set[vbk][address - 0x8000] : 0xFF;

    else if (address >= 0x9800 && address <= 0x9FFF) {
        if (can_get_vram()) {
            if (vbk) return tile_attributes[address - 0x9800].read_byte();
            else     return background_map [address - 0x9800];
        }

        else
            return 0xFF;
    }

    else if (address >= 0xFE00 && address <= 0xFE9F) {
        address -= 0xFE00;

        if (can_get_oam() && !gb->dma->is_transfering())
            return sprites[address >> 2].read_byte(address);
        else
            return 0xFF;
    }

    switch (address) {
        case 0xFF40:
            return lcdc.read(0xFF40);
        case 0xFF41:
            return lcdc_stat | BIT7;
        case 0xFF42:
            return scroll_y;
        case 0xFF43:
            return scroll_x;
        case 0xFF44:
            return scan_line;
        case 0xFF45:
            return ly_compare;
        case 0xFF46:
            return 0xFF;
        case 0xFF47:
            return dmg_palette.get_palette();
        case 0xFF48:
            return dmg_sprite_palettes[0].get_palette();
        case 0xFF49:
            return dmg_sprite_palettes[1].get_palette();
        case 0xFF4A:
            return window_y;
        case 0xFF4B:
            return window_x;
        case 0xFF4F:
            return gb->gbc_mode ? (vbk | 0xFE) : 0xFF;
        case 0xFF68:
            return gb->gbc_mode ? color_palette.get_index() : 0xFF;
        case 0xFF69:
            return (gb->gbc_mode && can_get_color_palettes()) ? color_palette.get_palette() : 0xFF;
        case 0xFF6A:
            return gb->gbc_mode ? color_sprite_palette.get_index() : 0xFF;
        case 0xFF6B:
            return (gb->gbc_mode && can_get_color_palettes()) ? color_sprite_palette.get_palette() : 0xFF;

        default:
            break;
    }

    LOG_WARNING("Gpu::read can't access address: 0x" + StringUtils::hex(address));

    return 0;
}

void Gpu::write(word address, byte value) {
    if (address >= 0x8000 && address <= 0x9FFF) {
        write_vram(address - 0x8000, value);
        return;
    }

    else if (address >= 0xFE00 && address <= 0xFE9F) {
        if (can_write_oam() && !gb->dma->is_transfering()) {
            address -= 0xFE00;

            sprites[address >> 2].write_byte(address, value);
        }

        return;
    }

    switch (address) {
        case 0xFF40:
            write_lcdc(value);
            return;
        case 0xFF41:
            lcdc_stat = (lcdc_stat & 0x07) | (value & 0xF8);

            if (lcdc.lcd_on())
                check_stat_intr();
            return;
        case 0xFF42:
            scroll_y = value;
            return;
        case 0xFF43:
            scroll_x = value;
            return;
        case 0xFF44:
            scan_line = 0;
            return;
        case 0xFF45:
            ly_compare = value;

            if (lcdc.lcd_on() && !(scan_line < 144 && !lcd_first_line && timer < 4)) {
                check_lyc();
                check_stat_intr();
            }
            return;
        case 0xFF47:
            dmg_palette.set_palette(value);
            return;
        case 0xFF48:
            dmg_sprite_palettes[0].set_palette(value);
            return;
        case 0xFF49:
            dmg_sprite_palettes[1].set_palette(value);
            return;
        case 0xFF4A:
            window_y = value;
            return;
        case 0xFF4B:
            window_x = value;
            return;
        case 0xFF4F:
            vbk = value & BIT0;
            return;
        case 0xFF68:
            if (gb->gbc_mode)
                color_palette.set_index(value);
            return;
        case 0xFF69:
            if (gb->gbc_mode && can_get_color_palettes())
                color_palette.set_palette(value);
            return;
        case 0xFF6A:
            if (gb->gbc_mode)
                color_sprite_palette.set_index(value);
            return;
        case 0xFF6B:
            if (gb->gbc_mode && can_get_color_palettes())
                color_sprite_palette.set_palette(value);
            return;

        default:
            break;
    }

    LOG_WARNING("Gpu::write can't access address: 0x" + StringUtils::hex(address));
}

void Gpu::write_oam(word address, byte value) {
    sprites[address >> 2].write_byte(address, value);
}

void Gpu::write_vram(word address, byte value) {
    if (!can_write_vram())
        return;

    if (address <= 0x17FF)
        tile_set[vbk][address] = value;

    else if (address <= 0x1FFF) {
        if (vbk) tile_attributes[address - 0x1800].write_byte(value);
        else     background_map [address - 0x1800] = value;
    }
}

void Gpu::write_lcdc(byte value) {
    bool lcd_was_on = lcdc.lcd_on();

    lcdc.write(0xFF40, value);

    // If the screen was turned off, then clear it.
    if (lcd_was_on && !lcdc.lcd_on()) {
        // The screen should not be turned off unless in VBLANK Mode
        if (gpu_mode != Mode_VBlank)
            LOG_WARNING("The screen shouldn't turn off while not in VBLANK");

        for (int i = 0; i < (160*144); i++)
            screen_buffer[i] = Color { 0xFF, 0xFF, 0xFF, 0xFF };

        set_mode(Mode_HBlank);

        scan_line = 0;
        off_clock = 0;
        lcd_first_line = false;
    }

    else if (!lcd_was_on && lcdc.lcd_on()) {
        timer = 0;
        scan_line = 0;
        window_counter = 0;
        lcd_first_line = true;
        set_mode(Mode_HBlank);

        check_lyc();
        check_stat_intr();
    }
}

void Gpu::tick() {
    if (!lcdc.lcd_on()) {
        off_clock++;

        // This is so if the Screen is off
        // The emulator isn't stuck in a loop
        // And can't exit
        if (off_clock >= 70224) {
            off_clock -= 70224;
            refresh_screen = 1;
        }

        return;
    }

    timer++;

    if (lcd_first_line) {
        if (timer == 80) {
            const unsigned int mode3_len = compute_mode3_duration();
            mode3_irq_tick = 80 + mode3_len;
            mode3_end      = 80 + mode3_len;
            set_mode(Mode_Vram);
            check_stat_intr();
        }
        else if (timer == mode3_end) {
            set_mode(Mode_HBlank);
            check_stat_intr();

            if (render_enabled) {
                render_background_scanline();
                render_window_scanline();
                render_sprite_scanline();
            }
        }
        else if (timer >= mode3_end && timer < 452) {
            if (gb->gbc_mode)
                gb->hdma->set_hblank();
        }

        if (timer == 452) {
            timer = 0;
            lcd_first_line = false;
            scan_line = 1;
            lcdc_stat &= ~BIT2;
            set_mode(Mode_HBlank);
            check_stat_intr(false, true, false);
        }

        return;
    }

    if (scan_line < 144) {
        if (timer == 4) {
            set_mode(Mode_Oam);
            check_lyc();
            check_stat_intr();
        }
        else if (timer == 80) {
            const unsigned int mode3_len = compute_mode3_duration();
            mode3_irq_tick = 80 + mode3_len;
            mode3_end      = 81 + mode3_len;
        }
        else if (timer == 84) {
            set_mode(Mode_Vram);
            check_stat_intr();
        }
        else if (timer == mode3_irq_tick) {
            check_stat_intr(false, false, true);
        }
        else if (timer == mode3_end) {
            set_mode(Mode_HBlank);
            check_stat_intr();

            if (render_enabled) {
                render_background_scanline();
                render_window_scanline();
                render_sprite_scanline();
            }
        }

        if (gpu_mode == Mode_HBlank && timer >= mode3_end) {
            if (gb->gbc_mode)
                gb->hdma->set_hblank();
        }

        if (scan_line == 143 && timer == 452 && gb->gbc_mode) {
            check_stat_intr(true);
        }

        if (timer == 456) {
            timer = 0;
            scan_line++;

            if (scan_line == 144) {
                set_mode(Mode_VBlank);
                check_lyc();
                check_stat_intr(!gb->gbc_mode);

                gb->cpu->trigger_interrupt(INT40);
                refresh_screen = 1;
            }
            else {
                lcdc_stat &= ~BIT2;
                set_mode(Mode_HBlank);
                check_stat_intr(false, true, false);
            }
        }
    }
    else {
        if (timer == 456) {
            timer = 0;
            scan_line++;

            if (scan_line == 154) {
                scan_line = 0;
                window_counter = 0;
                lcdc_stat &= ~BIT2;
                set_mode(Mode_HBlank);
                check_stat_intr(false, true, false);
            }
            else {
                check_lyc();
                check_stat_intr();
            }
        }
    }
}

unsigned int Gpu::compute_mode3_duration() const {
    unsigned int duration = 172 + (scroll_x & 7);

    if (lcdc.sprite_on()) {
        const int height = lcdc.sprite_size();
        int sprite_count = 0;
        int bucket_stall[23] = {};

        for (int i = 0; i < 40; i++) {
            const Sprite &s = sprites[i];
            if ((s.get_y() <= scan_line) && ((s.get_y() + height) > scan_line)) {
                const int oam_x = s.read_byte(1);
                if (oam_x < 168) {
                    duration += 6;
                    const int pos = oam_x + (scroll_x & 7);
                    const int bucket = pos >> 3;
                    const int stall = 5 - (pos & 7);
                    if (stall > bucket_stall[bucket])
                        bucket_stall[bucket] = stall;
                }

                if (++sprite_count == 10)
                    break;
            }
        }

        for (int b = 0; b < 23; b++)
            duration += bucket_stall[b];
    }

    if (lcdc.window_on() && (lcdc.background_on() || gb->gbc_mode) && window_y <= scan_line && window_x <= 166)
        duration += 6;

    return duration;
}

void Gpu::check_lyc() {
    if (ly_compare == scan_line)
        lcdc_stat |= BIT2;
    else
        lcdc_stat &= ~BIT2;
}

void Gpu::check_stat_intr(bool vblank_trigger, bool oam_trigger, bool hblank_trigger) {
    const bool hblank_active = hblank_trigger || (gpu_mode == Mode_HBlank && (lcd_first_line || timer >= mode3_end));
    const bool oam_active    = oam_trigger    || (gpu_mode == Mode_Oam);

    if ((hblank_active && (lcdc_stat & BIT3)) ||
        (gpu_mode == Mode_VBlank && (lcdc_stat & BIT4)) ||
        (oam_active    && (lcdc_stat & BIT5)) ||
        (vblank_trigger && (lcdc_stat & BIT5)) || // OAM enable also triggers VBLANK
        ((lcdc_stat & BIT6) && (lcdc_stat & BIT2)))
    {
        if (!stat_intr) {
            gb->cpu->trigger_interrupt(INT48);
            stat_intr = 1;
        }
    }

    else
        stat_intr = 0;
}

void Gpu::render_background_scanline() {
    Color *buffer = &screen_buffer[scan_line * 160];

    if (lcdc.background_on() || gb->gbc_mode) {
        word map_offset = lcdc.background_map();

        word Y = scan_line + scroll_y;

        word tile_y = ((Y >> 3) & 31) << 5;
        Y &= 7;

        word X, tile_map_address, tile_id;
        byte tile_x, pixel;

        bool background_tile = lcdc.background_tile();

        byte lo, hi;
        word tile_addr;

        // GBC stuff
        if (gb->gbc_mode) {
            // Render the scanline
            for (int x = 0; x < 160; x++, buffer++) {
                X = x + scroll_x;
                tile_x = (X >> 3) & 31;
                X &= 7;

                tile_map_address = map_offset + tile_y + tile_x;

                if (!background_tile)
                    tile_id = s8(background_map[tile_map_address]) + 256;
                else
                    tile_id = background_map[tile_map_address];

                // It is necessary to recalculate the Y position
                // every pass because Y-Flip may change it.
                Y = (scan_line + scroll_y) & 7;

                if (tile_attributes[tile_map_address].x_flip())
                    X = 7 - X;
                if (tile_attributes[tile_map_address].y_flip())
                    Y = 7 - Y;

                tile_addr = (tile_id << 4) + (Y << 1);
                lo = tile_set[tile_attributes[tile_map_address].vbank()][tile_addr+0] << X;
                hi = tile_set[tile_attributes[tile_map_address].vbank()][tile_addr+1] << X;
                pixel = (lo >> 7) | ((hi >> 6) & 0b10);

                *buffer = color_palette[tile_attributes[tile_map_address].pal_num()][pixel];

                scan_line_row_priority[x] = tile_attributes[tile_map_address].priority();
                scan_line_row[x] = pixel;
            }
        }

        else {
            // Render the scanline
            for (int x = 0; x < 160; x++, buffer++) {
                X = x + scroll_x;
                tile_x = (X >> 3) & 31;
                X &= 7;

                tile_map_address = map_offset + tile_y + tile_x;

                if (!background_tile)
                    tile_id = s8(background_map[tile_map_address]) + 256;
                else
                    tile_id = background_map[tile_map_address];

                tile_addr = (tile_id << 4) + (Y << 1);
                lo = tile_set[0][tile_addr+0] << X;
                hi = tile_set[0][tile_addr+1] << X;
                pixel = (lo >> 7) | ((hi >> 6) & 0b10);

                *buffer = dmg_palette[pixel];
                scan_line_row[x] = pixel;
            }
        }
    }
}

void Gpu::render_window_scanline() {
    // Check to see if the Window is enabled
    if (!lcdc.window_on())
        return;

    // Check if the window is off screen
    if (window_y > scan_line || window_x > 166)
        return;

    Color *buffer = &screen_buffer[scan_line * 160];

    // Get the Relative Window Position
    byte win_y = window_counter++;

    // Find where the tile-map is
    word map_offset = lcdc.window_map();

    // Get the Y coordinate of the tile in 8 pixel size
    word tile_y = (win_y >> 3) << 5;

    // Get the X position of the window
    int win_x = window_x - 7;

    byte tile_x;
    word tile_map_address;
    word tile;
    byte pixel;
    byte X;
    byte Y = win_y & 7;

    word tile_addr;
    byte lo, hi;

    // Go through each pixel on the screen
    for (int x = 0; x < 160; x++, buffer++) {
        // Make sure the window isn't to the right
        if (x < win_x)
            continue;

        if ((x - win_x) < 0)
            continue;

        // Get the X coordinate of the tile in 8 pixel size
        tile_x = (x - win_x) >> 3;

        tile_map_address = map_offset + tile_y + tile_x;

        // Get the Tile-ID from the VRAM
        tile = background_map[tile_map_address];

        // If BG & Window tileset is enabled, then treat the
        // Tile-ID as signed number plus the offset
        if (!lcdc.background_tile())
            tile = 256 + s8(tile);

        // Get X coordinate of the current pixel in the tile
        X = (x - win_x) & 7;

        if (gb->gbc_mode) {
            Y = win_y & 7;

            if (tile_attributes[tile_map_address].x_flip())
                X = 7 - X;
            if (tile_attributes[tile_map_address].y_flip())
                Y = 7 - Y;

            tile_addr = (tile << 4) + (Y << 1);
            lo = tile_set[tile_attributes[tile_map_address].vbank()][tile_addr+0] << X;
            hi = tile_set[tile_attributes[tile_map_address].vbank()][tile_addr+1] << X;
            pixel = (lo >> 7) | ((hi >> 6) & 0b10);

            *buffer = color_palette[tile_attributes[tile_map_address].pal_num()][pixel];

            scan_line_row_priority[x] = tile_attributes[tile_map_address].priority();
        }

        else {
            tile_addr = (tile << 4) + (Y << 1);
            lo = tile_set[0][tile_addr+0] << X;
            hi = tile_set[0][tile_addr+1] << X;
            pixel = (lo >> 7) | ((hi >> 6) & 0b10);

            // Draw the pixel to the screen
            *buffer = dmg_palette[pixel];
        }

        scan_line_row[x] = pixel;
    }
}

void Gpu::render_sprite_scanline() {
    if (!lcdc.sprite_on())
        return;

    Color *buffer;
    Sprite *s;

    int height = lcdc.sprite_size();
    byte mask  = (height == 16) ? 0xFE : 0xFF;
    byte tile_row, color;

    int sprite_count = 0;

    for (int i = 0; i < 40; i++) {
        s = &sprites[i];

        if ((s->get_y() <= scan_line) && ((s->get_y() + height) > scan_line)) {
            int j = sprite_count;

            if (!gb->gbc_mode) {
                while (j > 0 && s->get_x() < obj_scanline[j-1]->get_x()) {
                    obj_scanline[j] = obj_scanline[j-1];
                    j--;
                }
            }

            obj_scanline[j] = s;

            if (++sprite_count == 10)
                break;
        }
    }

    int pixel_x;

    word tile_addr;
    byte hi, lo;
    byte X;

    for (int i = sprite_count-1; i >= 0; i--) {
        s = obj_scanline[i];
        buffer = &screen_buffer[scan_line*160 + s->get_x()];

        if (s->y_flip())
            tile_row = height - 1 - (scan_line - s->get_y());
        else
            tile_row = scan_line - s->get_y();

        for (int x = 0; x < 8; x++, buffer++) {
            pixel_x = s->get_x() + x;

            if (pixel_x < 0 || pixel_x >= 160)
                continue;

            if (gb->gbc_mode) {
                if (lcdc.background_on()) { // Master priority on CGB
                    if (scan_line_row_priority[pixel_x] && scan_line_row[pixel_x])
                        continue;

                    else if (s->priority() && scan_line_row[pixel_x])
                        continue;
                }
            }

            else if (s->priority() && scan_line_row[pixel_x])
                continue;

            X = s->x_flip() ? (7 - x) : x;

            if (gb->gbc_mode) {
                tile_addr = ((s->get_tile() & mask) << 4) + (tile_row << 1);
                lo = tile_set[s->color_vram()][tile_addr+0] << X;
                hi = tile_set[s->color_vram()][tile_addr+1] << X;
                color = (lo >> 7) | ((hi >> 6) & 0b10);

                if (color)
                    *buffer = color_sprite_palette[s->color_palette()][color];
            }

            else {
                tile_addr = ((s->get_tile() & mask) << 4) + (tile_row << 1);
                lo = tile_set[0][tile_addr+0] << X;
                hi = tile_set[0][tile_addr+1] << X;
                color = (lo >> 7) | ((hi >> 6) & 0b10);

                if (color)
                    *buffer = dmg_sprite_palettes[s->dmg_palette()][color];
            }
        }
    }
}

inline void Gpu::set_mode(Mode mode) {
    gpu_mode = mode;
    lcdc_stat = (lcdc_stat & 0xFC) | mode;
}

bool Gpu::can_get_vram() const {
    if (!lcdc.lcd_on())
        return true;
    if (gpu_mode == Mode_Vram)
        return false;
    return !(!lcd_first_line && scan_line < 144 && timer >= 80 && timer < 84);
}

bool Gpu::can_write_vram() const {
    return !lcdc.lcd_on() || gpu_mode != Mode_Vram;
}

bool Gpu::can_get_oam() const {
    if (!lcdc.lcd_on())
        return true;
    if (lcd_first_line)
        return gpu_mode != Mode_Vram;
    if (scan_line < 144)
        return timer >= mode3_end;
    return true;
}

bool Gpu::can_write_oam() const {
    if (!lcdc.lcd_on())
        return true;
    if (!lcd_first_line && scan_line < 144 && timer >= 80 && timer < 84)
        return true;
    return gpu_mode != Mode_Oam && gpu_mode != Mode_Vram;
}

bool Gpu::can_get_color_palettes() const {
    return gpu_mode != Mode_Vram;
}

bool Gpu::can_corrupt_oam(int &row) const {
    if (gb->gbc_mode || !lcdc.lcd_on() || gpu_mode != Mode_Oam || gb->dma->is_transfering())
        return false;

    row = timer / 4;
    return row >= 1 && row < 20;
}

word Gpu::read_oam_word(int row, int word_idx) const {
    const Sprite &sprite = sprites[row * 2 + (word_idx >> 1)];
    word base = (word_idx & 1) << 1;

    return sprite.read_byte(base) | (sprite.read_byte(base + 1) << 8);
}

void Gpu::write_oam_word(int row, int word_idx, word value) {
    Sprite &sprite = sprites[row * 2 + (word_idx >> 1)];
    word base = (word_idx & 1) << 1;

    sprite.write_byte(base, value & 0xFF);
    sprite.write_byte(base + 1, value >> 8);
}

void Gpu::corrupt_oam_row(bool is_write) {
    int row = 0;
    if (!can_corrupt_oam(row))
        return;

    word a = read_oam_word(row, 0);
    word b = read_oam_word(row - 1, 0);
    word c = read_oam_word(row - 1, 2);

    word new_word = is_write ? (((a ^ c) & (b ^ c)) ^ c) : (b | (a & c));
    write_oam_word(row, 0, new_word);

    for (int i = 1; i < 4; i++)
        write_oam_word(row, i, read_oam_word(row - 1, i));
}

void Gpu::corrupt_oam_read() {
    corrupt_oam_row(false);
}

void Gpu::corrupt_oam_write() {
    corrupt_oam_row(true);
}

void Gpu::corrupt_oam_read_inc_dec() {
    int row = 0;
    if (!can_corrupt_oam(row))
        return;

    if (row >= 4 && row < 19) {
        word a = read_oam_word(row - 2, 0);
        word b = read_oam_word(row - 1, 0);
        word c = read_oam_word(row, 0);
        word d = read_oam_word(row - 1, 2);

        write_oam_word(row - 1, 0, (b & (a | c | d)) | (a & c & d));

        for (int i = 0; i < 4; i++) {
            word w = read_oam_word(row - 1, i);
            write_oam_word(row, i, w);
            write_oam_word(row - 2, i, w);
        }
    }

    corrupt_oam_read();
}

void Gpu::save_state(State &state) {
    lcdc.save_state(state);

    dmg_palette.save_state(state);
    dmg_sprite_palettes[0].save_state(state);
    dmg_sprite_palettes[1].save_state(state);

    for (int i = 0; i < 40; i++)
        sprites[i].save_state(state);

    state.write_data(tile_set[0], 0x1800);
    state.write_data(background_map, 0x800);

    state.write8(gpu_mode);

    state.write32(timer);
    state.write32(off_clock);
    state.write32(mode3_irq_tick);
    state.write32(mode3_end);

    state.write8(window_y);
    state.write8(window_x);
    state.write8(window_counter);

    state.write8(scroll_x);
    state.write8(scroll_y);
    state.write8(scan_line);
    state.write8(ly_compare);
    state.write8(lcdc_stat);
    state.write8(stat_intr);
    state.write8(lcd_first_line);

    if (gb->gbc_mode) {
        for (int i = 0; i < 0x800; i++)
            tile_attributes[i].save_state(state);

        color_palette.save_state(state);
        color_sprite_palette.save_state(state);

        state.write_data(tile_set[1], 0x1800);

        state.write8(vbk);
    }
}

void Gpu::load_state(State &state) {
    lcdc.load_state(state);

    dmg_palette.load_state(state);
    dmg_sprite_palettes[0].load_state(state);
    dmg_sprite_palettes[1].load_state(state);

    for (int i = 0; i < 40; i++)
        sprites[i].load_state(state);

    state.read_data(tile_set[0], 0x1800);
    state.read_data(background_map, 0x800);

    gpu_mode = (Mode)state.read8();

    timer     = state.read32();
    off_clock = state.read32();
    mode3_irq_tick = state.read32();
    mode3_end      = state.read32();

    window_y       = state.read8();
    window_x       = state.read8();
    window_counter = state.read8();

    scroll_x   = state.read8();
    scroll_y   = state.read8();
    scan_line  = state.read8();
    ly_compare = state.read8();
    lcdc_stat      = state.read8();
    stat_intr      = state.read8();
    lcd_first_line = state.read8();

    if (gb->gbc_mode) {
        for (int i = 0; i < 0x800; i++)
            tile_attributes[i].load_state(state);

        color_palette.load_state(state);
        color_sprite_palette.load_state(state);

        state.read_data(tile_set[1], 0x1800);

        vbk = state.read8();
    }
}
