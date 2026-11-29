cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 17)

project(Azayaka VERSION 1.0 LANGUAGES CXX)

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake" ${CMAKE_MODULE_PATH})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
if (MSVC)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
else()
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -O3 -flto")
	if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
		set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ffat-lto-objects")
	endif()
endif()

find_package(PNG)
if (PNG_FOUND)
	add_definitions(-DUSE_PNG)
endif()

find_package(OpenGL)
if (OpenGL_FOUND)
	add_definitions(-DUSE_GL)
endif()

include_directories(src)

find_package(SDL3)
if (SDL3_FOUND)
	add_subdirectory(src/sdl)
endif()

enable_testing()

find_package(GTest QUIET)
if (NOT GTest_FOUND)
	include(FetchContent)
	FetchContent_Declare(
		googletest
		GIT_REPOSITORY https://github.com/google/googletest.git
		GIT_TAG v1.15.2
		GIT_SHALLOW TRUE
	)
	set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
	set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
	FetchContent_MakeAvailable(googletest)

	if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		foreach(gtest_target gtest gtest_main gmock gmock_main)
			if (TARGET ${gtest_target})
				target_compile_options(${gtest_target} PRIVATE -O0 -fno-lto)
			endif()
		endforeach()
	endif()
endif()

add_subdirectory(src/common)
add_subdirectory(src/core)
add_subdirectory(src/tester)
add_subdirectory(src/tests)

if (EXISTS "${PROJECT_SOURCE_DIR}/tests")
	add_test(
		NAME Azayaka-tester
		COMMAND Azayaka-tester "${PROJECT_SOURCE_DIR}/tests"
	)
	set_tests_properties(Azayaka-tester PROPERTIES TIMEOUT 60)
endif()

file(COPY data DESTINATION bin)
