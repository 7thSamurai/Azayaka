// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>

typedef std::vector <std::string> CsvRow;

class Csv
{
public:
    Csv();

    int load(const std::string &file_path);

    const CsvRow &operator [] (int index) const;

    int find_header(const std::string &col_header) const;

    int get_num_of_cols() const;
    int get_num_of_rows() const;

private:
    std::vector <CsvRow> rows;

    int num_of_cols;
};
