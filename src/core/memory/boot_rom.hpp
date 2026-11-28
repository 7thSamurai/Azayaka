// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"

#include <string>

class BootRom : public Component
{
public:
    BootRom(GameBoy *gb);
    ~BootRom();

    int load(const std::string &file_path);

    byte read(word address) override;
    void write(word address, byte value) override;

private:
    byte *data;
    byte enabled;
};
