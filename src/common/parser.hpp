// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <map>

class Option
{
public:
    Option(const std::string &long_option, char short_option, int num_of_args);
    virtual ~Option();

    std::string get_long_option() const;
    char get_short_option() const;
    int get_num_of_args() const;

    virtual std::string get_description() const = 0;

    virtual void set(char **argv, int index) = 0;

private:
    std::string long_option;
    char short_option;
    int num_of_args;
};

class Parser
{
public:
    void add_option(Option *option);

    int parse(int argc, char **argv, int &index);

private:
    int parse_long (int argc, char **argv, int &index);
    int parse_short(int argc, char **argv, int &index);

    std::map <std::string, Option*> long_options;
    std::map <char, Option*> short_options;
};
