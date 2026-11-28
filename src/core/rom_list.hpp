// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <map>

class RomList
{
public:
    RomList();
    RomList(const std::string &directory);

    bool is_valid();

    std::string get_directory() const;
    void set_directory(const std::string &directory);

    void get_files_names(std::vector <std::string> &file_names);
    std::string get_file_path(const std::string &file_name);

    void update();

private:
    std::string directory;

    std::map <std::string, std::string> files;
};
