// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/types.hpp"

#include <vector>
#include <map>

class Mmu;

class MemoryDebugger
{
public:
    MemoryDebugger();
    ~MemoryDebugger();

    void add_watchpoint(word address, Mmu *mmu);
    void remove_watchpoint(word address);
    void clear_watchpoints();

    void get_watchpoints(std::vector <word> &watchpoints);

    // Returns true if any watch-points were triggered
    bool update_watchpoints(Mmu *mmu);

private:
    std::map <word, byte> watchpoints;
};
