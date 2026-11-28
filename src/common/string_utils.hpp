// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

namespace StringUtils {

std::string hex(unsigned int n, unsigned int digits);

template<typename T>
std::string hex(const T &n) {
    // Automatically determine the number of digits required to represent the type
    return hex(n, sizeof(T) * 2);
}

int as_hex(char c);
int from_hex(const std::string &str);

bool is_a_num2 (const std::string &num);
bool is_a_num10(const std::string &num);
bool is_a_num16(const std::string &num);

std::string ftos(float f, int precision=2);

std::string to_lower(const std::string &s);
std::string to_upper(const std::string &s);

} // StringUtils
