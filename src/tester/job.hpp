// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <string>
#include <vector>

class IniFile;
class TestSuite;

// Single ROM test job for the worker pool
class Job
{
public:
    Job(TestSuite *suite, std::string rom_path, std::string name, std::string bmp_path, std::size_t result_index);

    // Run this single test job
    bool run(const IniFile &config, std::string &error_msg) const;

    // Run a batch of jobs in parallel across worker threads
    static bool run_all(const std::vector<Job> &jobs, const IniFile &config);

private:
    TestSuite *suite;
    std::string rom_path;
    std::string name;
    std::string bmp_path;
    std::size_t result_index;
};
