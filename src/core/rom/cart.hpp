// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

#include <string>

class State;
class BinaryFile;

class Cart {
public:
    Cart();
    virtual ~Cart();

    void init();

    int load_ecart (const std::string &file_path);
    void save_ecart(const std::string &file_path);

    void load_data(BinaryFile &file);

    virtual unsigned int rom_size  () const = 0;
    virtual unsigned int ecart_size() const = 0;

    enum UsageType {
        UsageType_Data       = 1,
        UsageType_InstrStart = 2,
        UsageType_Instr      = 3
    };

    virtual byte read_byte(word address, UsageType usage) = 0;
    virtual void write_byte(word address, byte value) = 0;

    void set_rom_type(byte rom_type);

    void save_state(State &state);
    void load_state(State &state);

    const byte *get_usage() const;

    virtual int get_usage(word address) = 0;

    int load_usage(const std::string &file_name);
    int dump_usage(const std::string &file_name) const;

protected:
    byte *data;
    byte *ecart;

    byte *rom_usage;

    byte rom_type;
};
