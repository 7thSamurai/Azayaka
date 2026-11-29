// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "core/component.hpp"
#include "common/logger.hpp"
#include "common/string_utils.hpp"

Component::Component(GameBoy *gb) {
    this->gb = gb;
}

Component::~Component() {
}

byte Component::read(word address) {
    LOG_WARNING("Component::read can't access address 0x" + StringUtils::hex(address));

    return 0;
}

void Component::write(word address, byte /*value*/) {
    LOG_WARNING("Component::write can't access address 0x" + StringUtils::hex(address));
}

byte Component::read_instruction(word address) {
    return read(address);
}

byte Component::read_operand(word address) {
    return read(address);
}
