// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

#include <string>

class Rtc
{
public:
    Rtc();

    void latch(byte value);

    byte get_reg(byte reg);
    void set_reg(byte reg, byte value);

    int load(const std::string &file_path);
    int save(const std::string &file_path);

private:
    void halt_timer(bool value);
    void update();
    void check_overflow();

    s64 timer;
    s64 last_time;

    byte seconds;
    byte minutes;
    byte hours;
    word days; // This is only 9-bits

    byte latch_value;

    bool halt;
    bool overflow;
};
