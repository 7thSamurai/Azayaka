// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>
#include <map>

class CsvFile
{
public:
    using Row = std::map<std::string, std::string>;
    using iterator = typename std::vector<Row>::iterator;
    using const_iterator = typename std::vector<Row>::const_iterator;

    CsvFile() = default;
    CsvFile(const std::string &path);

    bool open(const std::string &path);

    const Row &operator [] (std::size_t index) const;
    const Row &at(std::size_t index) const;

    std::size_t num_rows() const;

    bool col_exists(const std::string &name);

    // Finds a row by looking for a certain value in a certain column
    const_iterator find_row(const std::string &col_name, const std::string &col_value) const;

    // Iterators
    iterator begin() { return rows.begin(); }
    iterator end() { return rows.end(); }
    const_iterator begin() const { return rows.begin(); }
    const_iterator end() const { return rows.end(); }

private:
    std::vector<std::string> header;
    std::vector<Row> rows;
};

