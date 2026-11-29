// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>
#include <memory>

class TestSuite;

class Tester
{
public:
    Tester() = default;
    ~Tester() = default;

    // Adds a test suite to the tester
    void add_suite(std::unique_ptr<TestSuite> suite);

    // Runs all the different test suites
    bool run(const std::string &results_csv, const std::vector<std::string> &suites);

    // Generate a markdown file of the test results at the given path
    bool gen_results(const std::string &path);

    // Returns true if all executed tests passed
    bool all_passed() const;

private:
    std::vector<std::unique_ptr<TestSuite>> suites;
};
