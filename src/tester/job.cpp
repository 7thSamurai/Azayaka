// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/job.hpp"
#include "tester/csv_file.hpp"
#include "tester/suite.hpp"
#include "core/gameboy.hpp"
#include "core/cpu/cpu.hpp"
#include "core/gpu/gpu.hpp"
#include "core/rom/rom.hpp"
#include "common/hash.hpp"
#include "common/image.hpp"
#include "common/string_utils.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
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

bool Job::run(const CsvFile &correct_results, std::string &error_msg) const {
    std::string error;
    GameBoy gb;

    // Attempt to load the ROM
    if (gb.load_rom(rom_path, error) < 0) {
        error_msg = "Error: Unable to load ROM " + rom_path;
        return false;
    }

    // Setup the Game Boy
    gb.init();
    gb.rom->set_save_enabled(false);
    gb.gpu->set_render_enabled(false);

    constexpr auto timeout = std::chrono::seconds(15);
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

    // Find the correct checksum
    auto it = correct_results.find_row("name", name);
    if (it == correct_results.end()) {
        error_msg = "Missing entry in CSV for " + name;
        return false;
    }

    // Get the checksum of the old screenshot
    bool old_exists = std::filesystem::is_regular_file(std::filesystem::path(bmp_path));
    auto old_checksum = Common::crc32(bmp_path);
    auto correct_checksum = std::stoul(it->find("crc32")->second, 0, 16);
    bool old_passed = old_exists && old_checksum == correct_checksum;

    // If the test timeouted, fill in the results ourselves
    if (timed_out) {
        TestSuite::Result result;
        result.name       = name;
        result.type       = suite->name();
        result.changed    = old_passed;
        result.created    = false;
        result.passed     = false;
        result.old_passed = old_passed;
        result.timed_out  = true;

        suite->results_[result_index] = std::move(result);

        return true;
    }

    // Make sure that a full frame is rendered to the screen buffer
    // (Finish the partial frame, and then complete a whole frame)
    gb.gpu->set_render_enabled(true);
    gb.run_frame();
    gb.run_frame();

    // Save a screenshot of the test results
    if (Common::save_bmp(bmp_path, gb.get_screen_buffer(), 160, 144) < 0) {
        error_msg = "Failed to save BMP " + bmp_path;
        return false;
    }

    // Check if the test passed
    auto new_checksum = Common::crc32(bmp_path);

    // Generate the result into its pre-allocated slot
    TestSuite::Result result;
    result.name       = name;
    result.type       = suite->name();
    result.changed    = old_exists ? new_checksum != old_checksum : true;
    result.created    = !old_exists;
    result.passed     = new_checksum == correct_checksum;
    result.old_passed = old_passed;
    result.timed_out  = false;

    suite->results_[result_index] = std::move(result);

    return true;
}

bool Job::run_all(const std::vector<Job> &jobs, const CsvFile &correct_results) {
    if (jobs.empty())
        return true;

    // Calculate the number of threads to use
    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) {
        num_threads = 1;
    }

    num_threads = std::min<unsigned int>(num_threads, jobs.size());

    std::atomic<std::size_t> next_index{0};
    std::atomic<bool> failed{false};
    std::mutex io_mutex;

    // Worker lambda function
    auto worker = [&]() {
        while (!failed.load(std::memory_order_relaxed)) {
            // Fetch the next job index
            std::size_t idx = next_index.fetch_add(1, std::memory_order_relaxed);
            if (idx >= jobs.size())
                break;

            const Job &job = jobs[idx];
            auto test_start = std::chrono::steady_clock::now();
            std::string error_msg;

            // Run the test
            if (!job.run(correct_results, error_msg)) {
                failed.store(true, std::memory_order_relaxed);
                std::lock_guard<std::mutex> lock(io_mutex);
                std::cerr << error_msg << std::endl;
                break;
            }

            // Calculate duration of the test
            auto test_end = std::chrono::steady_clock::now();
            auto time = std::chrono::duration_cast<std::chrono::milliseconds>(test_end - test_start);
            const auto &result = job.suite->results_[job.result_index];

            // Print results
            std::lock_guard<std::mutex> lock(io_mutex);
            if (result.timed_out) {
                std::cout << "\033[1;93m[TIMEOUT]\033[0m ";
            }
            else if (result.passed) {
                std::cout << "\033[1;92m[PASSED]\033[0m ";
            }
            else {
                std::cout << "\033[1;91m[FAILED]\033[0m ";
            }

            std::cout << result.type << "/" << result.name
                      << " (" << StringUtils::format_seconds(time) << ")" << std::endl;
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

    return !failed.load();
}
