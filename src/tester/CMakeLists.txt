# SPDX-FileCopyrightText: 2020-2026 Zachary Collins
#
# SPDX-License-Identifier: MIT

project(Azayaka-tester)

add_executable(Azayaka-tester
	csv.cpp
	main.cpp
	results.cpp
)

target_link_libraries(Azayaka-tester PRIVATE core)
