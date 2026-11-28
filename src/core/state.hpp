// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"
#include "common/binary_file.hpp"

#include <vector>
#include <string>

class State
{
public:
    virtual ~State() { }

    virtual void write8(u8 value)   = 0;
    virtual void write16(u16 value) = 0;
    virtual void write32(u32 value) = 0;

    virtual void write_data(const void *data, unsigned int size) = 0; // Size is in bytes

    virtual u8  read8 () = 0;
    virtual u16 read16() = 0;
    virtual u32 read32() = 0;

    virtual void read_data(void *data, unsigned int size) = 0; // Size is in bytes
};

class State_File : public State
{
public:
    int open_read (const std::string &file_path);
    int open_write(const std::string &file_path);
    void close();

    void write8(u8 value)   override;
    void write16(u16 value) override;
    void write32(u32 value) override;

    void write_data(const void *data, unsigned int size) override;;

    u8  read8 () override;
    u16 read16() override;
    u32 read32() override;

    void read_data(void *data, unsigned int size) override;

private:
    BinaryFile file;
};

class RewindSeries;

class State_Memory : public State
{
    friend RewindSeries;
public:
    unsigned int size() const;
    bool is_empty() const;
    void clear();

    void write8(u8 value)   override;
    void write16(u16 value) override;
    void write32(u32 value) override;

    void write_data(const void *data, unsigned int size) override;

    u8  read8 () override;
    u16 read16() override;
    u32 read32() override;

    void read_data(void *data, unsigned int size) override;

private:
    std::vector <u8> memory;
};
