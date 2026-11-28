// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/rom/mbc2.hpp"
#include "common/logger.hpp"
#include "common/string_utils.hpp"

Mbc2::Mbc2(int rom_size_num, int ram_size_num) : Mbc(rom_size_num, ram_size_num) {
}

unsigned int Mbc2::rom_size() const {
    return (0x4000 * 16);
}

unsigned int Mbc2::ecart_size() const {
    return 512;
}

byte Mbc2::read_byte(word address, UsageType usage) {
    if (address <= 0x3FFF) {
        rom_usage[address] = usage;
        return data[address];
    }

    else if (address <= 0x7FFF) {
        rom_usage  [rom_offset + (address - 0x4000)] = usage;
        return data[rom_offset + (address - 0x4000)];
    }

    else if (address >= 0xA000 && address <= 0xBFFF) {
        if (ram_on)
            return ecart[address & 0x01FF] | 0xF0;
        else
            return 0xFF;
    }

    else
        LOG_WARNING("Mbc2::read_byte can't access address 0x" + StringUtils::hex(address));

    return 0;
}

void Mbc2::write_byte(word address, byte value) {
    if (address <= 0x3FFF) {
        if (address & 0x100) {
            rom_bank = value & 0x0F;
            if (!rom_bank)
                rom_bank = 1;

            rom_bank &= rom_bank_mask;
            rom_offset = rom_bank * 0x4000;
        }

        else
            ram_on = (value & 0x0F) == 0x0A;
    }

    else if (address >= 0xA000 && address <= 0xBFFF) {
        if (ram_on)
            ecart[address & 0x01FF] = value & 0x0F;
    }

    else
        LOG_WARNING("Mbc2::write_byte can't access address 0x" + StringUtils::hex(address));
}
