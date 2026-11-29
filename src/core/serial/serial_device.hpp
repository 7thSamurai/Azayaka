// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

class SerialDevice
{
public:
    virtual ~SerialDevice() { }

    virtual bool send() = 0;
    virtual void receive(bool bit) = 0;
};

class SerialDeviceNull : public SerialDevice
{
public:
    bool send() { return 1; }
    void receive(bool /*bit*/) { }
};
