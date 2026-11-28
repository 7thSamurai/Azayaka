// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#pragma once

#include <string>

class Logger
{
public:
    Logger();
    ~Logger();

    enum Level {
        Info,    // General information
        Notice,  // Important Notice
        Warning, // Warning
        Debug,   // Verbose debugging information
        Error,   // Fatal Error
    };

    void log(const std::string &msg, Level level);

    void enable(bool enabled);
    void enable_verbose(bool enabled);

    // Singleton
    static Logger &get_instance();

private:
    bool enabled, verbose_enabled;
};

#define LOG_INFO(msg) \
    do { \
        Logger::get_instance().log(msg, Logger::Level::Info); \
    } while (0)

#define LOG_NOTICE(msg) \
    do { \
        Logger::get_instance().log(msg, Logger::Level::Notice); \
    } while (0)

#define LOG_WARNING(msg) \
    do { \
        Logger::get_instance().log(msg, Logger::Level::Warning); \
    } while (0)

#define LOG_DEBUG(msg) \
    do { \
        Logger::get_instance().log(msg, Logger::Level::Debug); \
    } while (0)

#define LOG_ERROR(msg) \
    do { \
        Logger::get_instance().log(msg, Logger::Level::Error); \
    } while (0)
