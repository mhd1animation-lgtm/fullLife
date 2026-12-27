// src/core/Logger.h
#pragma once

#include <format>
#include <string_view>
#include <source_location>

namespace core {

    enum class LogLevel {
        Trace,
        Info,
        Warn,
        Error,
        Fatal
    };

    class Logger {
    public:
        static void Init(std::string_view logFilePath = "fullLife.log");
        static void Shutdown();

        static void Log(LogLevel level, std::string_view message,
            const std::source_location& loc = std::source_location::current());

        template <typename... Args>
        static void Trace(std::format_string<Args...> fmt, Args&&... args) {
            Log(LogLevel::Trace, std::format(fmt, std::forward<Args>(args)...));
        }

        template <typename... Args>
        static void Info(std::format_string<Args...> fmt, Args&&... args) {
            Log(LogLevel::Info, std::format(fmt, std::forward<Args>(args)...));
        }

        template <typename... Args>
        static void Warn(std::format_string<Args...> fmt, Args&&... args) {
            Log(LogLevel::Warn, std::format(fmt, std::forward<Args>(args)...));
        }

        template <typename... Args>
        static void Error(std::format_string<Args...> fmt, Args&&... args) {
            Log(LogLevel::Error, std::format(fmt, std::forward<Args>(args)...));
        }

        template <typename... Args>
        static void Fatal(std::format_string<Args...> fmt, Args&&... args) {
            Log(LogLevel::Fatal, std::format(fmt, std::forward<Args>(args)...));
        }
    };

} // namespace core

// Macros مريحة للطباعة السريعة مع التقاط اسم الملف والسطر تلقائياً
#define LOG_TRACE(...) ::core::Logger::Trace(__VA_ARGS__)
#define LOG_INFO(...)  ::core::Logger::Info(__VA_ARGS__)
#define LOG_WARN(...)  ::core::Logger::Warn(__VA_ARGS__)
#define LOG_ERROR(...) ::core::Logger::Error(__VA_ARGS__)
#define LOG_FATAL(...) ::core::Logger::Fatal(__VA_ARGS__)