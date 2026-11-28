// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/logger.hpp"

#include <iostream>

Logger::Logger() {
    enabled = 1;
    verbose_enabled = 0;
}

Logger::~Logger() {
}
// verbose verbosity
void Logger::log(const std::string &msg, Level level) {
    if (!enabled)
        return;

    if (level == Level::Debug && !verbose_enabled)
        return;

#ifdef __linux__
    switch (level) {
        case Level::Info:
        case Level::Debug:
            std::cout << msg << std::endl;
            break;

        case Level::Notice:
            std::cout << "\033[1;92m" << msg << "\033[0m" << std::endl;
            break;

        case Level::Warning:
            std::cout << "\033[1;93m" << msg << "\033[0m" << std::endl;
            break;

        case Level::Error:
            std::cout << "\033[1;91m" << msg << "\033[0m" << std::endl;
            break;
    }
#else
    std::cout << msg << std::endl;
#endif
}

void Logger::enable(bool enabled) {
    this->enabled = enabled;
}

void Logger::enable_verbose(bool enabled) {
    verbose_enabled = enabled;
}

Logger &Logger::get_instance() {
    // Singleton
    static Logger logger;

    return logger;
}
