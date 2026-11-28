// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "core/component.hpp"
#include "core/serial/serial_device.hpp"

class State;

class Serial : public Component, public SerialDevice
{
public:
    Serial(GameBoy *gb);
    ~Serial();

    void tick();

    bool send();
    void receive(bool bit);

    byte read(word address) override;
    void write(word address, byte value) override;

    void save_state(State &state);
    void load_state(State &state);

    void set_serial_device(SerialDevice *serial_device);

private:
    void start_transfer();
    void check_transfer();

    byte data;
    byte control;

    bool transfering;
    int length, count;
    int timer;

    bool internal_clock;

    SerialDevice *serial_device;
};
