// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>

class GameBoy;
class CsvFile;
class Job;

// Base test suite
class TestSuite
{
public:
    // Test Results data structure
    struct Result {
        std::string name;
        std::string type;
        std::string error_msg;

        bool changed = false;
        bool created = false;
        bool passed = false;
        bool old_passed = false;
        bool timed_out = false;
        bool errored = false;
    };

    TestSuite(const std::string &base_path);
    virtual ~TestSuite() = default;

    // Discover ROMs and enqueue jobs for this suite
    bool prepare_jobs(std::vector<Job> &jobs);

    // Run the test suite (Returns false if there are any errors getting the ROMs to run)
    bool run(const CsvFile &correct_results);

    // Get the test results
    const std::vector<Result> &results() const;

    // Get the name of the test suite
    virtual const char *name() const = 0;

    // Get the title of the test suite
    virtual const char *title() const = 0;

protected:
    // Checks if the test has finished
    virtual bool done(GameBoy &gb) = 0;

    std::string base_path;

private:
    friend class Job;

    std::vector<Result> results_;
};

// Blargg's tests
class BlarggSuite : public TestSuite
{
public:
    using TestSuite::TestSuite;

    const char *name () const override;
    const char *title() const override;

protected:
    bool done(GameBoy &gb) override;
};

// Gekkio's Mooneye Test Suite
class MooneyeSuite : public TestSuite
{
public:
    using TestSuite::TestSuite;

    const char *name () const override;
    const char *title() const override;

protected:
    bool done(GameBoy &gb) override;
};
