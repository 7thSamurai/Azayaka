// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "common/types.hpp"

#include <cstdio>
#include <string>

class BinaryFile
{
public:
    enum Mode {
        Mode_Read,
        Mode_Write
    };

    enum Pos {
        Pos_Beg = 0,
        Pos_Cur = 1,
        Pos_End = 2
    };

    BinaryFile();
    BinaryFile(const std::string &path, Mode mode);

    ~BinaryFile();

    bool open(const std::string &path, Mode mode);
    void close();

    bool is_open() const;

    void seek(int offset, Pos pos);
    unsigned int tell();

    unsigned int size();

    bool read(void *data, unsigned int size);
    u8  read8();
    u16 read16();
    u32 read32();
    u64 read64();

    bool write(const void *data, unsigned int size);
    void write8 (u8  value);
    void write16(u16 value);
    void write32(u32 value);
    void write64(u64 value);

private:
    std::FILE *file;
};

#pragma once
