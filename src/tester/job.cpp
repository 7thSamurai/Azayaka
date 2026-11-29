// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/job.hpp"
#include "tester/suite.hpp"
#include "core/gameboy.hpp"
#include "core/cpu/cpu.hpp"
#include "core/gpu/gpu.hpp"
#include "core/rom/rom.hpp"
#include "common/hash.hpp"
#include "common/image.hpp"
#include "common/ini_file.hpp"
#include "common/string_utils.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <thread>
#include <utility>

Job::Job(TestSuite *suite, std::string rom_path, std::string name, std::string bmp_path, std::size_t result_index)
    : suite(suite),
      rom_path(std::move(rom_path)),
      name(std::move(name)),
      bmp_path(std::move(bmp_path)),
      result_index(result_index) 
{
}

bool Job::run(const IniFile &config, std::string &error_msg) const {
    auto record_error = [&](const std::string &msg) {
        TestSuite::Result result;
        result.name      = name;
        result.type      = suite->name();
        result.error_msg = msg;
        result.errored   = true;

        suite->results_[result_index] = std::move(result);
        error_msg = msg;
        return false;
    };

    const std::string section_name = std::string(suite->name()) + "/" + name;
    const IniFile::Section *defaults = config.get_section("defaults");
    const IniFile::Section *test_cfg = config.get_section(section_name);

    const bool skip   = test_cfg && test_cfg->get_bool("skip", false);
    const bool xfail  = test_cfg && test_cfg->get_bool("xfail", false);
    const std::string reason = test_cfg ? test_cfg->get_str("reason") : "";

    if (skip) {
        TestSuite::Result result;
        result.name    = name;
        result.type    = suite->name();
        result.details = reason;
        result.skipped = true;
        result.xfail   = xfail;

        suite->results_[result_index] = std::move(result);
        return true;
    }

    int default_timeout_secec = defaults ? defaults->get_int("timeout_secec", 15) : 15;
    int timeout_sec = test_cfg ? test_cfg->get_int("timeout_secec", default_timeout_secec) : default_timeout_secec;
    if (timeout_sec < 1)
        timeout_sec = 1;

    std::string mode = test_cfg ? StringUtils::to_lower(test_cfg->get_str("mode")) : "";

    auto lookup_checksum = [&](unsigned long &checksum_out, std::string &ini_error) -> bool {
        if (!test_cfg || !test_cfg->has_key("crc32")) {
            ini_error = "Missing crc32 entry in INI for " + section_name;
            return false;
        }

        std::string crc_str = test_cfg->get_str("crc32");
        if (crc_str.empty()) {
            ini_error = "Empty crc32 value in INI for " + section_name;
            return false;
        }

        try {
            std::size_t pos = 0;
            checksum_out = std::stoul(crc_str, &pos, 16);
            if (pos != crc_str.size()) {
                ini_error = "Invalid crc32 '" + crc_str + "' in INI for " + section_name;
                return false;
            }
        }
        catch (const std::exception &) {
            ini_error = "Invalid crc32 '" + crc_str + "' in INI for " + section_name;
            return false;
        }

        return true;
    };

    std::string error;
    GameBoy gb;

    // Attempt to load the ROM (with optional forced DMG/CGB mode from INI)
    int load_res = 0;
    if (mode.empty()) {
        load_res = gb.load_rom(rom_path, error);
    }
    else if (mode == "cgb") {
        load_res = gb.load_rom_force_mode(rom_path, error, true);
    }
    else if (mode == "dmg") {
        load_res = gb.load_rom_force_mode(rom_path, error, false);
    }
    else {
        return record_error("Invalid mode '" + mode + "' in INI for " + section_name);
    }

    if (load_res < 0) {
        return record_error("Unable to load ROM " + rom_path + (error.empty() ? "" : " (" + error + ")"));
    }

    // Setup the Game Boy
    gb.init();
    gb.rom->set_save_enabled(false);
    gb.gpu->set_render_enabled(false);

    auto context = suite->begin_test(gb, name);

    const auto timeout = std::chrono::seconds(timeout_sec);
    auto start_time = std::chrono::steady_clock::now();
    bool timed_out = false;

    // Run until the test is complete, checking periodically to avoid overhead
    while (!suite->done(gb)) {
        // Check for a timeout
        if (std::chrono::steady_clock::now() - start_time >= timeout) {
            timed_out = true;
            break;
        }

        for (int i = 0; i < 4096; i++)
            gb.cpu->step();
    }

    // Get the checksum of the old screenshot
    bool old_exists = std::filesystem::is_regular_file(std::filesystem::path(bmp_path));
    auto old_checksum = Common::crc32(bmp_path);

    unsigned long correct_checksum = 0;
    std::string ini_error;
    bool has_crc = lookup_checksum(correct_checksum, ini_error);
    bool old_passed = has_crc && old_exists && old_checksum == correct_checksum;

    // If the test timed out, fill in the results ourselves
    if (timed_out) {
        TestSuite::Result result;
        result.name       = name;
        result.type       = suite->name();
        result.changed    = old_passed;
        result.created    = false;
        result.passed     = false;
        result.old_passed = old_passed;
        result.timed_out  = true;
        result.xfail      = xfail;

        suite->results_[result_index] = std::move(result);

        return true;
    }

    // Evaluate suite-native pass/fail before running extra display frames
    auto native_check = suite->check_result(gb, name, context.get());

    // Make sure that a full frame is rendered to the screen buffer
    // (Finish the partial frame, and then complete a whole frame)
    gb.gpu->set_render_enabled(true);
    gb.run_frame();
    gb.run_frame();

    // Save a screenshot of the test results
    if (Common::save_bmp(bmp_path, gb.get_screen_buffer(), 160, 144) < 0) {
        return record_error("Failed to save BMP " + bmp_path);
    }

    auto new_checksum = Common::crc32(bmp_path);

    bool passed = false;
    if (native_check == TestSuite::CheckResult::UseChecksum) {
        if (!has_crc) {
            return record_error(ini_error);
        }
        passed = (new_checksum == correct_checksum);
    }
    else {
        passed = (native_check == TestSuite::CheckResult::Passed);
    }

    // Generate the result into its pre-allocated slot
    TestSuite::Result result;
    result.name       = name;
    result.type       = suite->name();
    result.details    = (!passed && xfail && !reason.empty()) ? reason : "";
    result.changed    = old_exists ? new_checksum != old_checksum : true;
    result.created    = !old_exists;
    result.passed     = passed;
    result.old_passed = old_passed;
    result.timed_out  = false;
    result.xfail      = xfail;

    suite->results_[result_index] = std::move(result);

    return true;
}

bool Job::run_all(const std::vector<Job> &jobs, const IniFile &config) {
    if (jobs.empty())
        return true;

    // Calculate the number of threads to use
    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) {
        num_threads = 1;
    }

    num_threads = std::min<unsigned int>(num_threads, jobs.size());

    std::atomic<std::size_t> next_index{0};
    std::mutex io_mutex;

    // Worker lambda function
    auto worker = [&]() {
        while (true) {
            // Fetch the next job index
            std::size_t idx = next_index.fetch_add(1, std::memory_order_relaxed);
            if (idx >= jobs.size())
                break;

            const Job &job = jobs[idx];
            auto test_start = std::chrono::steady_clock::now();
            std::string error_msg;

            // Run the test
            bool ok = job.run(config, error_msg);

            // Calculate duration of the test
            auto test_end = std::chrono::steady_clock::now();
            auto time = std::chrono::duration_cast<std::chrono::milliseconds>(test_end - test_start);
            const auto &result = job.suite->results_[job.result_index];

            // Print results
            std::lock_guard<std::mutex> lock(io_mutex);
            if (!ok || result.errored) {
                std::cout << "\033[1;91m[ERROR]\033[0m " << result.type << "/" << result.name
                          << " (" << StringUtils::format_seconds(time) << ") - " << error_msg << std::endl;
                continue;
            }

            if (result.skipped) {
                std::cout << "\033[1;96m[SKIP]\033[0m   ";
            }
            else if (result.timed_out) {
                std::cout << "\033[1;93m[TIMEOUT]\033[0m ";
            }
            else if (result.xfail && result.passed) {
                std::cout << "\033[1;96m[XPASS]\033[0m  ";
            }
            else if (result.xfail && !result.passed) {
                std::cout << "\033[1;93m[XFAIL]\033[0m  ";
            }
            else if (result.passed) {
                std::cout << "\033[1;92m[PASSED]\033[0m ";
            }
            else {
                std::cout << "\033[1;91m[FAILED]\033[0m ";
            }

            std::cout << result.type << "/" << result.name;
            if (!result.skipped) {
                std::cout << " (" << StringUtils::format_seconds(time) << ")";
            }
            if (!result.details.empty()) {
                std::cout << " - " << result.details;
            }
            std::cout << std::endl;
        }
    };

    if (num_threads == 1) {
        worker();
    }
    else {
        // Create the threads
        std::vector<std::thread> threads;
        threads.reserve(num_threads);

        for (unsigned int i = 0; i < num_threads; i++)
            threads.emplace_back(worker);

        for (auto &thread : threads)
            thread.join();
    }

    return true;
}
