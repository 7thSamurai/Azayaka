// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"
#include "core/gameboy.hpp"
#include "core/rom/rom.hpp"
#include "core/cpu/cpu.hpp"
#include "core/memory/mmu.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace TestHelpers {

class TempDir {
public:
    explicit TempDir(const std::string &prefix = "azayaka_test") {
        auto stamp = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        path_ = std::filesystem::temp_directory_path() / (prefix + "_" + stamp);
        std::filesystem::create_directories(path_);
    }

    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }

    std::string file(const std::string &name) const {
        return (path_ / name).string();
    }

    const std::filesystem::path &path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

inline std::vector<byte> make_rom_image(
    unsigned int size_bytes,
    byte cart_type = 0x00,
    byte rom_size_code = 0x00,
    byte ram_size_code = 0x00,
    bool gbc_flag = false,
    const std::string &title = "AZAYAKA_TEST"
) {
    std::vector<byte> rom(size_bytes, 0x00);

    static const byte nintendo_logo[48] = {
        0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
        0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E, 0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
        0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E
    };

    for (int i = 0; i < 48; i++)
        rom[0x0104 + i] = nintendo_logo[i];

    for (size_t i = 0; i < title.size() && i < 15; i++)
        rom[0x0134 + i] = static_cast<byte>(title[i]);

    if (gbc_flag)
        rom[0x0143] = 0x80;

    rom[0x0147] = cart_type;
    rom[0x0148] = rom_size_code;
    rom[0x0149] = ram_size_code;

    // Header checksum (0x0134..0x014C)
    byte checksum = 0;
    for (int i = 0x0134; i <= 0x014C; i++)
        checksum = static_cast<byte>(checksum - rom[i] - 1);
    rom[0x014D] = checksum;

    return rom;
}

inline bool write_binary_file(const std::string &path, const std::vector<byte> &bytes) {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open())
        return false;
    out.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return out.good();
}

// Loads a 32KB Plain ROM with optional program bytes placed at 0x0100
inline bool load_program_into_gb(GameBoy &gb, const TempDir &dir, const std::vector<byte> &program, bool gbc_mode = false, const std::string &name = "prog.gb") {
    auto rom = make_rom_image(0x8000, 0x00, 0x00, 0x00, gbc_mode);
    for (size_t i = 0; i < program.size() && (0x0100 + i) < rom.size(); i++)
        rom[0x0100 + i] = program[i];

    std::string rom_path = dir.file(name);
    if (!write_binary_file(rom_path, rom))
        return false;

    std::string err;
    if (gb.load_rom_force_mode(rom_path, err, gbc_mode) < 0)
        return false;

    gb.rom->set_save_enabled(false);
    gb.init();
    return true;
}

} // namespace TestHelpers
