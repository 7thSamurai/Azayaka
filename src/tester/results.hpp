// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "tester/csv.hpp"
#include "core/types.hpp"

#include <vector>

class Results
{
public:
    Results();

    int init(const std::string &csv_path);

    void add_result(const std::string &rom_name, u32 checksum);
    int save_results(const std::string &file_path);

private:
    Csv csv;

    std::vector <std::string> blargg_results;
    std::vector <std::string> mooneye_results;

    int blargg_passed, mooneye_passed;

    int type_col, name_col, crc32_col;
};
