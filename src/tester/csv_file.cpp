// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/csv_file.hpp"

#include <fstream>
#include <sstream>
#include <optional>
#include <algorithm>

CsvFile::CsvFile(const std::string &path) : CsvFile() {
    open(path);
}

bool CsvFile::open(const std::string &path) {
    // Open the file
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    // Reads a line and returns the tokenized contents
    auto parse_line = [&]() -> std::optional<std::vector<std::string>> {
        // Read the line
        std::string str;
        if (!std::getline(file, str))
            return {};

        // Tokenize the line
        std::stringstream ss;
        ss << str;

        // Split at any colons
        std::vector<std::string> tokens;
        while (std::getline(ss, str, ','))
            tokens.push_back(str);

        return std::optional<std::vector<std::string>>(tokens);
    };

    // Read the header
    auto value = parse_line();
    if (!value)
        return false;

    header = *value;

    // Parse the rest of the values
    while (value = parse_line()) {
        // Make sure that this row isn't bigger than the header row
        if (value->size() > header.size())
            return false;

        // Populate the row
        Row row;
        for (std::size_t i = 0; i < value->size(); i++)
            row.insert(std::make_pair(header.at(i), value->at(i)));

        // Add the row
        rows.push_back(row);
    }

    file.close();

    return true;
}

const CsvFile::Row &CsvFile::operator [] (std::size_t index) const {
    return rows.at(index);
}

const CsvFile::Row &CsvFile::at(std::size_t index) const {
    return rows.at(index);
}

std::size_t CsvFile::num_rows() const {
    return rows.size();
}

bool CsvFile::col_exists(const std::string &name) {
    return std::find(header.begin(), header.end(), name) != header.end();
}

CsvFile::const_iterator CsvFile::find_row(const std::string &col_name, const std::string &col_value) const {
    // Search for the row looking for a certain value
    return std::find_if(
        rows.begin(),
        rows.end(),
        [&](const auto &row) {
            auto it = row.find(col_name);
            return it != row.end() && it->second == col_value;
        }
    );
}

