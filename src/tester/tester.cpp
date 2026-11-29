// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/tester.hpp"
#include "tester/job.hpp"
#include "tester/suite.hpp"
#include "common/ini_file.hpp"
#include "common/string_utils.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <algorithm>

void Tester::add_suite(std::unique_ptr<TestSuite> suite) {
    suites.push_back(std::move(suite));
}

bool Tester::run(const std::string &config_ini, const std::vector<std::string> &suites) {
    // Validate the suite names
    for (const auto &suite_name : suites) {
        // Search for the suite name
        auto it = std::find_if(this->suites.begin(), this->suites.end(), [&](const auto &suite) {
            return suite->name() == suite_name;
        });

        // Error out if not present
        if (it == this->suites.end()) {
            std::cerr << "Invalid suite name " << suite_name << std::endl;
            return false;
        }
    }

    std::cout << "\r\033[1;92m[======]\033[0m Starting Azayaka Tester..." << std::endl;
    std::cout << "\r\033[1;92m[======]\033[0m Copyright (C) 2020-2026 Zach Collins\n" << std::endl;

    // Load the optional INI manifest if present
    IniFile config;
    if (std::filesystem::exists(config_ini)) {
        if (config.load(config_ini) < 0) {
            std::cerr << "Failed to load the INI file " << config_ini << std::endl;
            return false;
        }
    }

    auto start = std::chrono::steady_clock::now();
    std::vector<Job> jobs;
    std::vector<TestSuite*> active_suites;

    // Collect jobs across all selected suites so they run together in one pool
    for (auto &suite : this->suites) {
        // Check if this is one of the suites that were specified to run
        if (suites.size() && std::find(suites.begin(), suites.end(), suite->name()) == suites.end())
            continue;

        std::size_t prev_size = jobs.size();
        if (!suite->prepare_jobs(jobs))
            return false;

        std::cout << "\033[1;92m[======]\033[0m Found " << (jobs.size() - prev_size) << " tests in " << suite->name() << " suite" << std::endl;
        active_suites.push_back(suite.get());
    }

    std::cout << "\n\033[1;92m[======]\033[0m Running " << jobs.size() << " tests..." << std::endl;

    if (!Job::run_all(jobs, config))
        return false;

    std::vector<TestSuite::Result> changed;

    // Keep track of how many tests passed and failed
    unsigned int passed  = 0;
    unsigned int failed  = 0;
    unsigned int skipped = 0;
    unsigned int xfailed = 0;
    bool all_created = true;

    std::cout << std::endl;

    for (auto *suite : active_suites) {
        unsigned int suite_passed  = 0;
        unsigned int suite_failed  = 0;
        unsigned int suite_skipped = 0;
        unsigned int suite_xfailed = 0;
        const auto &suite_results = suite->results();

        for (const auto &result : suite_results) {
            if (result.skipped) {
                skipped++;
                suite_skipped++;
                continue;
            }

            if (result.passed) {
                passed++;
                suite_passed++;
            }
            else if (result.xfail) {
                xfailed++;
                suite_xfailed++;
            }
            else {
                failed++;
                suite_failed++;
            }

            if (result.changed)
                changed.push_back(result);

            // Keep track if all the result files are newly created, that
            // way we can shutup about any changes if this is a first run
            if (!result.created)
                all_created = false;
        }

        std::cout << "\033[1;92m[------]\033[0m " << suite->name() << ": "
                  << suite_passed << "/" << suite_results.size()
                  << " passed (" << suite_failed << " failed";
        if (suite_xfailed > 0)
            std::cout << ", " << suite_xfailed << " xfailed";
        if (suite_skipped > 0)
            std::cout << ", " << suite_skipped << " skipped";
        std::cout << ")" << std::endl;
    }

    // Print out any changed results
    if (changed.size() && !all_created) {
        std::cout << "\n\033[1;93m[======]\033[0m " << changed.size() << " test results changed" << std::endl;;

        for (const auto &result : changed) {
            // Check if the file was newly created
            if (result.created)
                std::cout << "\033[1;93m[CREATE]\033[0m (";
            else
                std::cout << "\033[1;93m[CHANGE]\033[0m (";

            // Last result
            if (result.created)
                std::cout << "?????? -> ";
            else if (result.old_passed)
                std::cout << "\033[1;92mpassed\033[0m -> ";
            else
                std::cout << "\033[1;91mfailed\033[0m -> ";

            // Current result
            if (result.passed)
                std::cout << "\033[1;92mpassed\033[0m) ";
            else
                std::cout << "\033[1;91mfailed\033[0m) ";

            std::cout << result.type << "/" << result.name << std::endl;
        }
    }

    // Find the time it took the tester to run
    auto end  = std::chrono::steady_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    unsigned int total_ran = passed + failed + xfailed;
    std::cout << "\n\033[1;92m[======]\033[0m Ran " << total_ran << " tests (" << StringUtils::format_seconds(time) << ")" << std::endl;

    if (failed == 0)
        std::cout << "\033[1;92m[------]\033[0m ";
    else
        std::cout << "\033[1;91m[------]\033[0m ";

    std::cout << passed << "/" << total_ran << " passed (" << failed << " failures";
    if (xfailed > 0)
        std::cout << ", " << xfailed << " xfailed";
    if (skipped > 0)
        std::cout << ", " << skipped << " skipped";
    std::cout << ")" << std::endl;

    return true;
}

bool Tester::gen_results(const std::string &path) {
    std::cout << "\r\033[1;92m[------]\033[0m Outputting Markdown results to " << path << std::endl;

    // Open the output file
    std::ofstream file(path);
    if (!file.is_open())
        return false;

    file << "# Test Results" << std::endl;

    // Go through each suite
    for (auto &suite : suites) {
        // Skip any empty results
        const auto &results = suite->results();
        if (results.empty())
            continue;

        // Output the suite section header
        file << "\n## " << suite->title() << "\n" << std::endl;

        // Count how many tests passed total
        unsigned int total_passed = 0;
        for (const auto &result : results) {
            if (result.passed)
                total_passed++;
        }

        // Output the ratio of the tests that passed
        file << "**" << total_passed << "/" << results.size() << " passed**\n" << std::endl;

        // Output the result table header
        file << "| Test | Result |" << std::endl;
        file << "| --- | --- |" << std::endl;

        // Print out each result row in the table
        for (const auto &result : results) {
            if (result.skipped)
                file << "| " + result.name + " | :fast_forward: (skipped) |" << std::endl;
            else if (result.passed)
                file << "| " + result.name + " | :+1: |" << std::endl;
            else if (result.xfail)
                file << "| " + result.name + " | :warning: (xfail) |" << std::endl;
            else if (result.errored)
                file << "| " + result.name + " | :x: (error) |" << std::endl;
            else if (result.timed_out)
                file << "| " + result.name + " | :x: (timeout) |" << std::endl;
            else
                file << "| " + result.name + " | :x: |" << std::endl;
        }
    }

    // Output the time and date that this file was generated at
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    file << "\nAutomatically generated at **" << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %X") << "**" << std::endl;

    file.close();

    return true;
}

bool Tester::all_passed() const {
    for (const auto &suite : suites) {
        for (const auto &result : suite->results()) {
            if (!result.skipped && !result.xfail && !result.passed)
                return false;
        }
    }

    return true;
}
