// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "core/audio/apu.hpp"
#include "core/audio/audio_driver.hpp"
#include "core/audio/frequency_sweep.hpp"
#include "core/audio/length_counter.hpp"
#include "core/audio/volume_envelope.hpp"
#include "core/defs.hpp"
#include "core/gameboy.hpp"
#include "core/settings.hpp"
#include "core/state.hpp"

#include <utility>
#include <vector>

namespace {

class MockAudioDriver : public AudioDriver {
public:
    int start(unsigned int sr, unsigned int bs) override {
        sample_rate = sr;
        buffer_size = bs;
        return 0;
    }

    void stop() override {}
    void pause(bool) override {}
    void set_sync_to_audio(bool sync) override { sync_to_audio = sync; }

    void internal_add_sample(s16 left, s16 right) override {
        samples.emplace_back(left, right);
    }

    std::vector<std::pair<s16, s16>> samples;
};

} // namespace

TEST(LengthCounterTest, CountsDownAndHandlesExtraClockAndPowerOff) {
    LengthCounter lc;
    lc.set_full_length(64);
    lc.set_length(60); // remaining = 4
    lc.set_frame_sequencer(0);

    // Enable length counter with trigger=0 on even frame_sequencer -> no extra clock
    lc.set_nr4(BIT6);
    EXPECT_TRUE(lc.is_enabled());
    EXPECT_FALSE(lc.is_zero());

    for (int i = 0; i < 4; i++)
        lc.step();
    EXPECT_TRUE(lc.is_zero());

    // Trigger with length == 0 reloads to full_length (64)
    lc.set_nr4(BIT7 | BIT6);
    EXPECT_FALSE(lc.is_zero());

    // Extra clock when enabling on odd frame_sequencer
    LengthCounter lc2;
    lc2.set_full_length(64);
    lc2.set_length(63); // remaining = 1
    lc2.set_frame_sequencer(1);
    lc2.set_nr4(BIT6); // Clocks once -> 0
    EXPECT_TRUE(lc2.is_zero());

    // Power off in GBC mode restores full_length
    lc2.power_off(true);
    EXPECT_FALSE(lc2.is_enabled());
    EXPECT_FALSE(lc2.is_zero());

    // Save/load state round-trip
    lc.set_length(50);
    State_Memory mem;
    lc.save_state(mem);
    lc.set_length(10);
    lc.load_state(mem);
    EXPECT_FALSE(lc.is_zero());
}

TEST(VolumeEnvelopeTest, StepsUpAndDownAndStopsAtBounds) {
    VolumeEnvelope env;
    // Starting volume 12, subtract mode, period 1 -> NR2 = 0xC1
    env.set_nr2(0xC1);
    EXPECT_EQ(env.get_nr2(), 0xC1);
    env.trigger();
    EXPECT_EQ(env.get_volume(), 12);

    env.step();
    EXPECT_EQ(env.get_volume(), 11);
    env.step();
    EXPECT_EQ(env.get_volume(), 10);

    // Starting volume 14, add mode, period 1 -> reaches 15 and stops
    env.set_nr2(0xE9);
    env.trigger();
    EXPECT_EQ(env.get_volume(), 14);
    env.step();
    EXPECT_EQ(env.get_volume(), 15);
    env.step();
    EXPECT_EQ(env.get_volume(), 15);

    // Period 0 uses starting_volume
    env.set_nr2(0x70);
    env.trigger();
    EXPECT_EQ(env.get_volume(), 7);
}

TEST(FrequencySweepTest, SweepsFrequencyDetectsOverflowAndNegateGlitch) {
    FrequencySweep sweep;
    // Period = 1, add (negate=0), shift = 1 -> NR10 = 0x11
    sweep.set_nr10(0x11);
    EXPECT_EQ(sweep.get_nr10(), 0x11);

    // Initial frequency = 500 (0x1F4)
    sweep.set_nr13(0xF4);
    sweep.set_nr14(0x01);
    sweep.trigger();
    EXPECT_TRUE(sweep.is_enabled());
    EXPECT_EQ(sweep.get_frequency(), 500);

    // Step 1: 500 + (500 >> 1) = 750
    sweep.step();
    EXPECT_EQ(sweep.get_frequency(), 750);
    EXPECT_TRUE(sweep.is_enabled());

    // Step 2: 750 + 375 = 1125; next check 1125 + 562 = 1687 <= 2047
    sweep.step();
    EXPECT_EQ(sweep.get_frequency(), 1125);
    EXPECT_TRUE(sweep.is_enabled());

    // Step 3: 1125 + 562 = 1687; next check 1687 + 843 = 2530 > 2047 -> overflow!
    sweep.step();
    EXPECT_FALSE(sweep.is_enabled());

    // Negate-then-clear glitch disables channel
    FrequencySweep sweep2;
    sweep2.set_nr10(0x19); // period=1, negate=1, shift=1
    sweep2.set_nr13(0x40);
    sweep2.set_nr14(0x00);
    sweep2.trigger(); // calculate() sets has_negated = 1
    EXPECT_TRUE(sweep2.is_enabled());

    sweep2.set_nr10(0x11); // clear negate after having negated
    EXPECT_FALSE(sweep2.is_enabled());
}

TEST(ApuTest, PowerControlRegistersWaveRamAndAudioDriverSampling) {
    GameBoy gb;
    gb.gbc_mode = false;

    MockAudioDriver driver;
    gb.bind_audio_driver(&driver);

    // Power on APU
    gb.apu->write(0xFF26, BIT7);
    EXPECT_EQ(gb.apu->read(0xFF26) & BIT7, BIT7);

    // NR50 & NR51 read/write
    gb.apu->write(0xFF24, 0x77);
    gb.apu->write(0xFF25, 0xF3);
    EXPECT_EQ(gb.apu->read(0xFF24), 0x77);
    EXPECT_EQ(gb.apu->read(0xFF25), 0xF3);

    // Trigger Channel 1
    gb.apu->write(0xFF10, 0x00);
    gb.apu->write(0xFF11, 0x80);
    gb.apu->write(0xFF12, 0xF0);
    gb.apu->write(0xFF13, 0x00);
    gb.apu->write(0xFF14, BIT7);
    EXPECT_NE(gb.apu->read(0xFF26) & BIT0, 0);

    // Tick APU >= 95 times -> MockAudioDriver receives a sample
    for (int i = 0; i < 100; i++)
        gb.apu->tick();
    EXPECT_FALSE(driver.samples.empty());

    // Wave RAM (0xFF30-0xFF3F)
    gb.apu->write(0xFF30, 0xAB);
    EXPECT_EQ(gb.apu->read(0xFF30), 0xAB);

    // Power off clears NR50, NR51, and channel enable flags
    gb.apu->write(0xFF26, 0x00);
    EXPECT_EQ(gb.apu->read(0xFF26), 0x70);
    EXPECT_EQ(gb.apu->read(0xFF24), 0x00);
    EXPECT_EQ(gb.apu->read(0xFF25), 0x00);
}

TEST(ApuTest, FractionalChannelVolumeDoesNotTruncateBeforeMixing) {
    GameBoy gb;
    gb.gbc_mode = false;

    MockAudioDriver driver;
    gb.bind_audio_driver(&driver);

    Settings settings;
    settings.audio_channel1_volume = 5; // 0.05f: max channel output 15 * 0.05 = 0.75 (< 1.0)
    gb.load_settings(settings);

    gb.apu->write(0xFF26, BIT7);
    gb.apu->write(0xFF24, 0x77);
    gb.apu->write(0xFF25, 0x11); // Channel 1 to left and right

    // High-frequency Channel 1 (freq=2047 -> 4-tick period) at volume 15, 50% duty
    gb.apu->write(0xFF10, 0x00);
    gb.apu->write(0xFF11, 0x80);
    gb.apu->write(0xFF12, 0xF0);
    gb.apu->write(0xFF13, 0xFF);
    gb.apu->write(0xFF14, BIT7 | 0x07);

    for (int i = 0; i < 800; i++)
        gb.apu->tick();

    bool saw_nonzero_signal = false;
    for (const auto &sample : driver.samples) {
        if (sample.first == -32000 && sample.second == -32000) {
            saw_nonzero_signal = true;
            break;
        }
    }
    EXPECT_TRUE(saw_nonzero_signal);
}
