# SPDX-FileCopyrightText: 2020-2026 Zachary Collins
#
# SPDX-License-Identifier: MIT

project(Azayaka-unit-tests)

add_executable(Azayaka-unit-tests
	apu_test.cpp
	common_test.cpp
	cpu_test.cpp
	gpu_test.cpp
	io_and_dma_test.cpp
	mmu_test.cpp
	rom_test.cpp
	system_test.cpp
	timer_test.cpp
)

target_link_libraries(Azayaka-unit-tests PRIVATE
	core
	GTest::gtest_main
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(Azayaka-unit-tests PRIVATE -O0 -fno-lto)
	target_link_options(Azayaka-unit-tests PRIVATE -O0 -fno-lto)
endif()

include(GoogleTest)
gtest_discover_tests(Azayaka-unit-tests)
