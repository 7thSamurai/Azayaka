// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include "common/color.hpp"
#include <string>

namespace Common {

// Saves a PNG or a BMP depending what you have when you compile
int save_image(const std::string &file_path, const Color *image, unsigned int width, unsigned int height);
int save_next_image(const std::string &file_path, const Color *image, unsigned int width, unsigned int height);

int save_bmp(const std::string &file_path, const Color *image, unsigned int width, unsigned int height);

#ifdef USE_PNG
int save_png(const std::string &file_path, const Color *image, unsigned int width, unsigned int height);
#endif

}
