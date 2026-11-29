// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/suite.hpp"
#include "tester/csv_file.hpp"
#include "tester/job.hpp"
#include "common/string_utils.hpp"

#include <iostream>
#include <filesystem>
#include <chrono>
#include <algorithm>
#include <utility>

TestSuite::TestSuite(const std::string &base_path) {
    this->base_path = base_path;
}

bool TestSuite::prepare_jobs(std::vector<Job> &jobs) {
    results_.clear();

    // Generate the path of the test suite
    auto suite_path = std::filesystem::path(base_path + "/" + name());
    auto results_path = base_path + "/results/" + name();

    // Make sure that the test suite directory exists
    if (!std::filesystem::exists(suite_path)) {
        std::cerr << "Error: Missing " << name() << " directory in " << base_path << std::endl;
        return false;
    }

    // And that it is actually a directory
    if (!std::filesystem::is_directory(suite_path)) {
        std::cerr << "Error: " << suite_path.string() << " is not a directory" << std::endl;
        return false;
    }

    // Create the results directory
    if (!std::filesystem::is_directory(std::filesystem::path(results_path)) && !std::filesystem::create_directories(std::filesystem::path(results_path))) {
        std::cerr << "Unable to create the results directory at " << results_path << std::endl;
        return false;
    }

    // Find the ROMs
    std::vector<std::string> roms;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(suite_path)) {
        if (!entry.is_regular_file())
            continue;

        // Only allow .gb or .gbc ROM files
        if (entry.path().extension() == ".gb" || entry.path().extension() == ".gbc")
            roms.push_back(entry.path().string());
    }

    // Make sure that some ROMs were found
    if (roms.empty()) {
        std::cerr << "Error: No ROMs were found in " << suite_path << std::endl;
        return false;
    }

    // Sort the ROMs alphabetically
    std::sort(roms.begin(), roms.end());

    // Pre-allocate result slots so worker threads can write without locking
    results_.resize(roms.size());

    // Create the jobs for the tests
    for (std::size_t i = 0; i < roms.size(); i++) {
        const auto &rom_path = roms[i];
        auto test_name = rom_path.substr(suite_path.string().size() + 1);
        auto bmp_path  = results_path + std::filesystem::path(rom_path.substr(suite_path.string().size())).replace_extension().string() + ".bmp";

        // Create output parent directories upfront to avoid filesystem races across threads
        auto parent_path = std::filesystem::path(bmp_path).parent_path();
        if (!std::filesystem::is_directory(parent_path) && !std::filesystem::create_directories(parent_path)) {
            std::cerr << "Failed to create directories " << parent_path.string() << std::endl;
            return false;
        }

        jobs.emplace_back(this, rom_path, std::move(test_name), std::move(bmp_path), i);
    }

    return true;
}

bool TestSuite::run(const CsvFile &correct_results) {
    // Grab the start time
    auto start = std::chrono::steady_clock::now();

    std::vector<Job> jobs;
    if (!prepare_jobs(jobs))
        return false;

    std::cout << "\n\033[1;92m[======]\033[0m Running " << jobs.size() << " tests from " << name() << " suite" << std::endl;

    if (!Job::run_all(jobs, correct_results))
        return false;

    unsigned int pass_count = 0;
    for (const auto &result : results_) {
        if (result.passed)
            pass_count++;
    }

    // Find the total time it took this suite to run
    auto end  = std::chrono::steady_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    // Print out status information
    std::cout << "\033[1;92m[------]\033[0m Ran " << results_.size() << " tests (" << StringUtils::format_seconds(time) << " sec)" << std::endl;
    std::cout << "\033[1;92m[------]\033[0m " << pass_count << "/" << results_.size() << " passed (" << (results_.size() - pass_count) << " failed)" << std::endl;

    return true;
}

const std::vector<TestSuite::Result> &TestSuite::results() const {
    return results_;
}
