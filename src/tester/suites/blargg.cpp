// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/suite.hpp"
#include "core/gameboy.hpp"
#include "core/cpu/cpu.hpp"
#include "core/memory/mmu.hpp"
#include "core/serial/serial_device.hpp"

namespace {

// For capturing the serial output for detecting pass/fail results
class SerialCapture : public SerialDevice
{
public:
    bool send() override {
        return true;
    }

    void receive(bool bit) override {
        current_byte = static_cast<byte>((current_byte << 1) | (bit ? 1 : 0));
        if (++bit_count == 8) {
            output.push_back(static_cast<char>(current_byte));
            current_byte = 0;
            bit_count = 0;
        }
    }

    const std::string &text() const {
        return output;
    }

private:
    byte current_byte = 0;
    int bit_count = 0;
    std::string output;
};

struct BlarggContext : public TestSuite::TestContext
{
    explicit BlarggContext(GameBoy &gb) : gb(gb) {
        gb.bind_serial_device(&serial);
    }

    ~BlarggContext() override {
        gb.bind_serial_device(nullptr);
    }

    GameBoy &gb;
    SerialCapture serial;
};

} // namespace

const char *BlarggSuite::name() const {
    return "blargg";
}

const char *BlarggSuite::title() const {
    return "Blargg's Tests";
}

std::unique_ptr<TestSuite::TestContext> BlarggSuite::begin_test(GameBoy &gb, const std::string & /*name*/) {
    return std::make_unique<BlarggContext>(gb);
}

bool BlarggSuite::done(GameBoy &gb) {
    auto pc = gb.cpu->get_pc();
    byte op = gb.mmu->read_byte(pc);

    if (op == 0x18 &&                      // jr
        gb.mmu->read_byte(pc+1) == 0xFE)   // -2
    {
        return true;
    }

    if (op == 0xC3 &&                             // jp
        gb.mmu->read_byte(pc+1) == (pc & 0xFF) && // LSB of pc
        gb.mmu->read_byte(pc+2) == (pc >> 8))     // MSB of pc
    {
        return true;
    }

    return false;
}

TestSuite::CheckResult BlarggSuite::check_result(GameBoy &gb, const std::string & /*name*/, TestContext *context) {
    // Check cartridge RAM status block
    // (Only some of the tests do this, the others are checked via serial)
    if (gb.mmu->read_byte(0xA001) == 0xDE &&
        gb.mmu->read_byte(0xA002) == 0xB0 &&
        gb.mmu->read_byte(0xA003) == 0x61)
    {
        byte status = gb.mmu->read_byte(0xA000);
        
        return status == 0x00 ? CheckResult::Passed : CheckResult::Failed;
    }

    // Check captured serial output (used by ROMs without cart RAM like cpu_instrs and instr_timing)
    if (auto *blargg_ctx = dynamic_cast<BlarggContext*>(context)) {
        const std::string &text = blargg_ctx->serial.text();
        if (!text.empty()) {
            bool has_passed = text.find("Passed") != std::string::npos;
            bool has_failed = text.find("Failed") != std::string::npos;

            if (has_passed && !has_failed) {
                return CheckResult::Passed;
            }
            if (has_failed) {
                return CheckResult::Failed;
            }
        }
    }

    return CheckResult::UseChecksum;
}
