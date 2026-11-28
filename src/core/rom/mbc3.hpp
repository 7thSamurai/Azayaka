// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/rom/mbc.hpp"
#include "core/rom/rtc.hpp"

class Mbc3 : public Mbc
{
public:
    Mbc3(int rom_size_num, int ram_size_num);

    unsigned int rom_size  () const override;
    unsigned int ecart_size() const override;

    byte read_byte(word address, UsageType usage) override;
    void write_byte(word address, byte value) override;

    int load_timer(const std::string &file_path);
    int save_timer(const std::string &file_path);

protected:
    //void mbc_save_state(State &state) override;
    //void mbc_load_state(State &state) override;

private:
    Rtc rtc;
};
