// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <map>
#include <list>
#include <unordered_map>

class IniFile
{
public:
    class Section {
        friend IniFile;
    public:
        Section(const std::string &name);

        bool has_key(const std::string &key) const;

        std::string get_str(const std::string &key, const std::string &default_val = "") const;
        int get_int(const std::string &key) const;
        int get_int(const std::string &key, int default_val) const;
        bool get_bool(const std::string &key, bool default_val = false) const;

        void set_str(const std::string &key, const std::string &value);
        void set_int(const std::string &key, int value);
        void set_bool(const std::string &key, bool value);

    private:
        std::string name;
        std::map <std::string, std::string> values;
    };

    int load(const std::string &file_path);
    int save(const std::string &file_path);

    Section *get_section(const std::string &name);
    const Section *get_section(const std::string &name) const;
    Section *get_or_create_section(const std::string &name);

private:
    void parse_line(const std::string &line);

    std::list <Section> sections;
    std::unordered_map<std::string, std::list<Section>::iterator> section_index;
};
