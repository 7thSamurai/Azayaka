// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>
#include <vector>

namespace File {

std::string remove_extension(const std::string &file_name);
std::string get_extension(const std::string &file_name);

bool exists(const std::string &path);
bool is_directory(const std::string &path);

void list_files(const std::string &path, std::vector <std::string> &output);
void list_files_recursively(const std::string &path, std::vector <std::string> &output);

// Example:
//   You pass "image.bmp" to this function
//   In the given directory, there are files called "image - 1.bmp", "image - 2.bmp" and "image - 3.bmp"
//   Then the returned value would be "image - 4.bmp"
std::string get_next_path(const std::string &file_path);

}
