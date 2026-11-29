// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <memory>
#include <string>
#include <vector>

class GameBoy;
class Job;

// Base test suite
class TestSuite
{
public:
    enum class CheckResult {
        Passed,
        Failed,
        UseChecksum
    };

    struct TestContext {
        virtual ~TestContext() = default;
    };

    // Test Results data structure
    struct Result {
        std::string name;
        std::string type;
        std::string error_msg;
        std::string details;

        bool changed = false;
        bool created = false;
        bool passed = false;
        bool old_passed = false;
        bool timed_out = false;
        bool errored = false;
        bool skipped = false;
        bool xfail = false;
    };

    TestSuite(const std::string &base_path);
    virtual ~TestSuite() = default;

    // Discover ROMs and enqueue jobs for this suite
    bool prepare_jobs(std::vector<Job> &jobs);

    // Get the test results
    const std::vector<Result> &results() const;

    // Get the name of the test suite
    virtual const char *name() const = 0;

    // Get the title of the test suite
    virtual const char *title() const = 0;

protected:
    // Optional per-test hook called after GameBoy::init() before execution
    virtual std::unique_ptr<TestContext> begin_test(GameBoy &/*gb*/, const std::string &/*name*/) {
        return nullptr;
    }

    // Checks if the test has finished
    virtual bool done(GameBoy &gb) = 0;

    // Evaluates native pass/fail once done(gb) returns true
    virtual CheckResult check_result(GameBoy &/*gb*/, const std::string &/*name*/, TestContext * /*context*/) {
        return CheckResult::UseChecksum;
    }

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
    std::unique_ptr<TestContext> begin_test(GameBoy &gb, const std::string &name) override;
    bool done(GameBoy &gb) override;
    CheckResult check_result(GameBoy &gb, const std::string &name, TestContext *context) override;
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
    CheckResult check_result(GameBoy &gb, const std::string &name, TestContext *context) override;
};
