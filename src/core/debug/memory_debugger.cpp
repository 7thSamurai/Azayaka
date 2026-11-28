// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/debug/memory_debugger.hpp"
#include "core/memory/mmu.hpp"
#include "common/string_utils.hpp"

#include <iostream>

MemoryDebugger::MemoryDebugger() {
}

MemoryDebugger::~MemoryDebugger() {
}

void MemoryDebugger::add_watchpoint(word address, Mmu *mmu) {
    watchpoints[address] = mmu->read_byte(address);
}

void MemoryDebugger::remove_watchpoint(word address) {
    auto it = watchpoints.find(address);

    if (it != watchpoints.end())
        watchpoints.erase(it);
}

void MemoryDebugger::clear_watchpoints() {
    watchpoints.clear();
}

void MemoryDebugger::get_watchpoints(std::vector <word> &watchpoints) {
    for (const auto &it : this->watchpoints)
        watchpoints.push_back(it.first);
}

bool MemoryDebugger::update_watchpoints(Mmu *mmu) {
    bool triggered = false;

    for (auto it = watchpoints.begin(); it != watchpoints.end(); it++) {
        byte data = mmu->read_byte(it->first);

        if (it->second != data) {
            it->second = data;
            triggered = true;
            std::cout << "Watchpoint triggered: 0x" << StringUtils::hex(it->first) << std::endl;
        }
    }

    return triggered;
}
