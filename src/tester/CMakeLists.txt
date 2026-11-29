# SPDX-FileCopyrightText: 2020-2026 Zachary Collins
#
# SPDX-License-Identifier: MIT

project(Azayaka-tester)

find_package(Threads REQUIRED)

add_executable(
    Azayaka-tester
	csv_file.cpp
	job.cpp
	main.cpp
	suite.cpp
	tester.cpp
	suites/blargg.cpp
	suites/mooneye.cpp
)

target_link_libraries(Azayaka-tester PRIVATE core Threads::Threads)
