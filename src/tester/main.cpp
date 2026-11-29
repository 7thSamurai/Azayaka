// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "tester/tester.hpp"
#include "tester/suite.hpp"
#include "common/logger.hpp"
#include "common/string_utils.hpp"
#include <iostream>
#include <filesystem>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <Test ROMs Directory> [Suites...]" << std::endl;
        return 1;
    }

    // Make sure that the given test directory is valid
    std::filesystem::path test_dir(argv[1]);
    if (!std::filesystem::is_directory(test_dir)) {
        std::cerr << "Invalid directory " << test_dir.string() << std::endl;
        return 1;
    }

    // Disable the logger so it isn't printing out a bunch of garbage we don't want
    Logger::get_instance().enable(0);

    // Create the tester and add the individual test suites
    Tester tester;
    tester.add_suite(std::make_unique<BlarggSuite> (test_dir.string()));
    tester.add_suite(std::make_unique<MooneyeSuite>(test_dir.string()));

    // If any specific suites were requested, generate a list of those
    std::vector<std::string> suites;
    for (int i = 2; i < argc; i++)
        suites.push_back(StringUtils::to_lower(argv[i]));

    // Run the tester
    auto csv_path = (test_dir / "test_results.csv").string();
    if (!tester.run(csv_path, suites)) {
        return 1;
    }

    if (!tester.gen_results((test_dir / "results" / "TestResults.md").string())) {
        std::cerr << "Unable to save results!" << std::endl;
        return 1;
    }

    return tester.all_passed() ? 0 : 1;
}
