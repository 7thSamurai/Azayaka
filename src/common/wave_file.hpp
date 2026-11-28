// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "common/binary_file.hpp"

#include <string>

class WaveFile
{
public:
    WaveFile();
    ~WaveFile();

    int open(const std::string &file_path, unsigned int sample_rate);
    void close();

    void write_sample(s16 left, s16 right);

private:
    void write4(const char *str);

    BinaryFile file;
    unsigned int num_of_samples;
};
