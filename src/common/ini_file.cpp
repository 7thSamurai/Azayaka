// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/ini_file.hpp"
#include "common/string_utils.hpp"

#include <exception>
#include <fstream>

namespace {

std::string trim(const std::string &s) {
    const char *ws = " \t\r\n";
    std::size_t start = s.find_first_not_of(ws);
    if (start == std::string::npos)
        return "";

    std::size_t end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
}

} // namespace

IniFile::Section::Section(const std::string &name) {
    this->name = name;
}

bool IniFile::Section::has_key(const std::string &key) const {
    return values.find(key) != values.end();
}

std::string IniFile::Section::get_str(const std::string &key, const std::string &default_val) const {
    auto it = values.find(key);

    if (it != values.end())
        return it->second;

    return default_val;
}

int IniFile::Section::get_int(const std::string &key) const {
    return std::stoi(get_str(key));
}

int IniFile::Section::get_int(const std::string &key, int default_val) const {
    auto it = values.find(key);
    if (it == values.end())
        return default_val;

    try {
        std::size_t pos = 0;
        int val = std::stoi(it->second, &pos);
        return pos == it->second.size() ? val : default_val;
    }
    catch (const std::exception &) {
        return default_val;
    }
}

bool IniFile::Section::get_bool(const std::string &key, bool default_val) const {
    auto it = values.find(key);
    if (it == values.end())
        return default_val;

    std::string val = StringUtils::to_lower(it->second);
    if (val == "true" || val == "1" || val == "yes")
        return true;
    if (val == "false" || val == "0" || val == "no")
        return false;

    return default_val;
}

void IniFile::Section::set_str(const std::string &key, const std::string &value) {
    values[key] = value;
}

void IniFile::Section::set_int(const std::string &key, int value) {
    values[key] = std::to_string(value);
}

void IniFile::Section::set_bool(const std::string &key, bool value) {
    values[key] = value ? "True" : "False";
}


int IniFile::load(const std::string &file_path) {
    sections.clear();
    section_index.clear();

    std::ifstream file(file_path);

    if (!file.is_open())
        return -1;

    std::string line;
    Section *current = nullptr;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line.front() == ';' || line.front() == '#')
            continue;

        if (line.front() == '[' && line.back() == ']') {
            std::string sec_name = trim(line.substr(1, line.size() - 2));
            current = get_or_create_section(sec_name);
        }
        else if (current != nullptr) {
            std::size_t pos = line.find_first_of('=');
            if (pos != std::string::npos) {
                std::string key = trim(line.substr(0, pos));
                std::string val = trim(line.substr(pos + 1));
                if (!key.empty())
                    current->set_str(key, val);
            }
        }
    }

    file.close();

    return 0;
}

int IniFile::save(const std::string &file_path) {
    std::ofstream file(file_path);

    if (!file.is_open())
        return -1;

    for (const Section &section : sections) {
        file << '[' << section.name << ']' << std::endl;

        for (auto it : section.values)
            file << it.first << '=' << it.second << std::endl;

        file << std::endl;
    }

    file.close();

    return 0;
}

IniFile::Section *IniFile::get_section(const std::string &name) {
    auto it = section_index.find(name);
    if (it != section_index.end())
        return &(*it->second);

    return nullptr;
}

const IniFile::Section *IniFile::get_section(const std::string &name) const {
    auto it = section_index.find(name);
    if (it != section_index.end())
        return &(*it->second);

    return nullptr;
}

IniFile::Section *IniFile::get_or_create_section(const std::string &name) {
    auto it = section_index.find(name);
    if (it != section_index.end())
        return &(*it->second);

    sections.emplace_back(name);
    auto list_it = std::prev(sections.end());
    section_index.emplace(name, list_it);
    return &(*list_it);
}

void IniFile::parse_line(const std::string &line) {
    // Skip comments
    std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed.front() == ';' || trimmed.front() == '#')
        return;

    std::size_t pos = trimmed.find_first_of('=');
    if (pos != std::string::npos && !sections.empty()) {
        std::string key = trim(trimmed.substr(0, pos));
        std::string val = trim(trimmed.substr(pos + 1));
        if (!key.empty())
            sections.back().set_str(key, val);
    }
}
