cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 17)

project(Azayaka VERSION 1.0 LANGUAGES CXX)

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake" ${CMAKE_MODULE_PATH})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -O3 -flto")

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

add_subdirectory(src/common)
add_subdirectory(src/core)
add_subdirectory(src/tester)

if (EXISTS "${PROJECT_SOURCE_DIR}/tests")
	add_test(
		NAME Azayaka-tester
		COMMAND Azayaka-tester "${PROJECT_SOURCE_DIR}/tests"
	)
	set_tests_properties(Azayaka-tester PROPERTIES TIMEOUT 60)
endif()

file(COPY data DESTINATION bin)
