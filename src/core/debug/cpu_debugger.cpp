// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/debug/cpu_debugger.hpp"
#include "core/cpu/cpu.hpp"

CpuDebugger::CpuDebugger() {
}

CpuDebugger::~CpuDebugger() {
}

void CpuDebugger::add_breakpoint(word address) {
    breakpoints.push_back(address);
}

void CpuDebugger::remove_breakpoint(word address) {
    int i = find_breakpoint(address);

    if (i != -1)
        breakpoints.erase(breakpoints.begin() + i);
}

void CpuDebugger::clear_breakpoints() {
    breakpoints.clear();
}

void CpuDebugger::get_breakpoints(std::vector <word> &breakpoints) {
    for (word address : this->breakpoints)
        breakpoints.push_back(address);
}

int CpuDebugger::find_breakpoint(word address) {
    for (unsigned int i = 0; i < breakpoints.size(); i++) {
        if (address == breakpoints.at(i))
            return i;
    }

    return -1;
}

void CpuDebugger::step(Cpu *cpu) {
    cpu->step();
}

int CpuDebugger::check_pc(Cpu *cpu) {
    for (word address : breakpoints) {
        if (address == cpu->get_pc())
            return address;
    }

    return -1;
}
