// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "common/types.hpp"

#include <string>

namespace Common {

u32 crc32(const u8 *buffer, unsigned int size);
u32 crc32(const std::string &file_path);

}
