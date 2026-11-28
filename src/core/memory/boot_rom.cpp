// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/memory/boot_rom.hpp"
#include "core/gameboy.hpp"
#include "core/memory/mmu.hpp"
#include "core/rom/rom.hpp"
#include "common/logger.hpp"
#include "common/string_utils.hpp"
#include "common/binary_file.hpp"

BootRom::BootRom(GameBoy *gb) : Component(gb) {
    data = nullptr;

    enabled = 0x00;
}

BootRom::~BootRom() {
    if (data != nullptr)
        delete[] data;
}

int BootRom::load(const std::string &file_path) {
    BinaryFile file(file_path, BinaryFile::Mode_Read);

    if (!file.is_open())
        return -1;

    unsigned int size = file.size();

    if (size != 0x100 && size != 0x900) {
        LOG_ERROR("BootRom::load Invalid size for BootRom: " + std::to_string(size));
        return -1;
    }

    data = new byte[size];
    file.read(data, size);

    return 0;
}

byte BootRom::read(word address) {
    if ((gb->gbc_mode && address < 0x900) || (address < 0x100)) {
        if (!enabled)
            return data[address];
        else {
            LOG_WARNING("BootRom::read can't access address 0x" + StringUtils::hex(address) + " when not enabled");
            return 0;
        }
    }

    else if (address == 0xFF50)
        return 0xFF;

    LOG_WARNING("BootRom::read can't access address 0x" + StringUtils::hex(address));

    return 0;
}

void BootRom::write(word address, byte value) {
    if (address == 0xFF50) {
        enabled = value;

        if (enabled) {
            gb->mmu->register_component(gb->rom, 0x0000, 0x00FF);

            if (gb->gbc_mode)
                gb->mmu->register_component(gb->rom, 0x0200, 0x08FF);
        }
        return;
    }

    LOG_WARNING("BootRom::write can't access address 0x" + StringUtils::hex(address));
}
