// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

#include <vector>

class Cpu;

class CpuDebugger
{
public:
    CpuDebugger();
    ~CpuDebugger();

    void add_breakpoint(word address);
    void remove_breakpoint(word address);
    void clear_breakpoints();

    void get_breakpoints(std::vector <word> &breakpoints);

    void step(Cpu *cpu);

    // Returns -1 if no breakpoint was reached, else the breakpoint
    int check_pc(Cpu *cpu);

private:
    int find_breakpoint(word address);

    std::vector <word> breakpoints;
};
