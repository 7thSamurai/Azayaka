// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/csv.hpp"

#include <fstream>
#include <sstream>

Csv::Csv() {
    num_of_cols = 0;
}

int Csv::load(const std::string &file_path) {
    rows.clear();

    std::ifstream file(file_path);
    if (!file.is_open())
        return -1;

    std::string value;

    while (std::getline(file, value)) {
        CsvRow row;

        std::stringstream line;
        line << value;

        while (std::getline(line, value, ','))
            row.push_back(value);

        rows.push_back(row);
        num_of_cols = row.size();
    }

    file.close();

    return 0;
}

const CsvRow &Csv::operator [] (int index) const {
    return rows.at(index);
}

int Csv::find_header(const std::string &col_header) const {
    for (unsigned int i = 0; i < rows.front().size(); i++) {
        if (rows.front().at(i) == col_header)
            return i;
    }

    return -1;
}

int Csv::get_num_of_cols() const {
    return num_of_cols;
}

int Csv::get_num_of_rows() const {
    return rows.size();
}
