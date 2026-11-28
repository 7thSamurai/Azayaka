// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/image.hpp"
#include "common/file_utils.hpp"

namespace Common {

int save_image(const std::string &file_path, const Color *image, unsigned int width, unsigned int height) {
#ifdef USE_PNG
    return save_png(file_path + ".png", image, width, height);
#else
    return save_bmp(file_path + ".bmp", image, width, height);
#endif
}

int save_next_image(const std::string &file_path, const Color *image, unsigned int width, unsigned int height) {
#ifdef USE_PNG
    std::string path = File::get_next_path(File::remove_extension(file_path) + ".png");
    return save_png(path, image, width, height);
#else
    std::string path = File::get_next_path(File::remove_extension(file_path) + ".bmp");
    return save_bmp(path, image, width, height);
#endif
}

}
