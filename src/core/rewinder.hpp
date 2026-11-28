// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <vector>

#include "types.hpp"
#include "state.hpp"

class GameBoy;

typedef std::vector <u8> CompressedState;

class RewindSeries {
public:
    RewindSeries();

    bool is_full() const;
    bool is_empty() const;

    void clear();

    void push(GameBoy &gb);
    void pop (GameBoy &gb);

    unsigned int get_memory_used() const;

    static const unsigned int frames_per_key = 255; // TODO: Find a good value for this

private:
    void compress  (State_Memory &state_in);
    void decompress(State_Memory &state_out);

    // LEB128
    void write_count(unsigned int count);
    unsigned int read_count(u8 **data);

    State_Memory key_state;

    CompressedState compressed_states[frames_per_key];
    unsigned int pos;
};

class Rewinder
{
public:
    Rewinder();
    ~Rewinder();

    void set_length(float seconds);

    void push(GameBoy &gb);
    void pop (GameBoy &gb);

    unsigned int get_memory_used() const;

    bool has_frames_left();

    void clear();

private:
    RewindSeries *rewind_series;
    unsigned int num_of_series;
    unsigned int pos, last_pos;

    bool out_of_frames;
};
