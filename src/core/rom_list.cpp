// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "rom_list.hpp"
#include "common/file_utils.hpp"

#include <filesystem>

RomList::RomList() {
    directory = "";
}

RomList::RomList(const std::string &directory) {
    this->directory = directory;
}

bool RomList::is_valid() {
    return File::is_directory(directory);
}

std::string RomList::get_directory() const {
    return directory;
}

void RomList::set_directory(const std::string &directory) {
    this->directory = directory;
}

void RomList::get_files_names(std::vector <std::string> &file_names) {
    file_names.clear();

    for (auto &file : files)
        file_names.push_back(file.first);
}

std::string RomList::get_file_path(const std::string &file_name) {
    return files.find(file_name)->second;
}

void RomList::update() {
    if (directory == "")
        return;

    files.clear();

    for (const auto &entry : std::filesystem::recursive_directory_iterator(directory)) {
        if (!entry.is_regular_file())
            continue;

        if (entry.path().extension() == ".gb" || entry.path().extension() == ".gbc")
            files[entry.path().filename().string()] = entry.path().string();
    }
}
