// src/core/Logger.cpp
#include "Logger.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>

namespace core {

    namespace {
        std::mutex g_logMutex;
        std::ofstream g_logFile;
        bool g_ansiEnabled = false;

        // Enable ANSI Escape Sequences on Windows Console
        void EnableVirtualTerminal() {
            HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
            if (hOut == INVALID_HANDLE_VALUE) return;

            DWORD dwMode = 0;
            if (!GetConsoleMode(hOut, &dwMode)) return;

            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            if (SetConsoleMode(hOut, dwMode)) {
                g_ansiEnabled = true;
            }
        }

        constexpr std::string_view LevelToString(LogLevel level) {
            switch (level) {
            case LogLevel::Trace: return "TRACE";
            case LogLevel::Info:  return "INFO ";
            case LogLevel::Warn:  return "WARN ";
            case LogLevel::Error: return "ERROR";
            case LogLevel::Fatal: return "FATAL";
            }
            return "UNKNOWN";
        }

        constexpr std::string_view LevelToColor(LogLevel level) {
            switch (level) {
            case LogLevel::Trace: return "\x1b[90m";    // Gray
            case LogLevel::Info:  return "\x1b[36m";    // Cyan (matches petroleum-blue theme)
            case LogLevel::Warn:  return "\x1b[33m";    // Yellow
            case LogLevel::Error: return "\x1b[91m";    // Bright Red
            case LogLevel::Fatal: return "\x1b[41;97m"; // White text on Red background
            }
            return "\x1b[0m";
        }

        std::string GetTimestamp() {
            const auto now = std::chrono::system_clock::now();
            const auto local = std::chrono::zoned_time{ std::chrono::current_zone(), now };
            return std::format("{:%H:%M:%S}", std::chrono::floor<std::chrono::seconds>(local.get_local_time()));
        }
    } // namespace

    void Logger::Init(std::string_view logFilePath) {
        std::scoped_lock lock(g_logMutex);

        EnableVirtualTerminal();

        g_logFile.open(std::filesystem::path(logFilePath), std::ios::out | std::ios::trunc);
        if (g_logFile.is_open()) {
            g_logFile << "=== fullLife Session Started ===\n";
            g_logFile.flush();
        }
    }

    void Logger::Shutdown() {
        std::scoped_lock lock(g_logMutex);
        if (g_logFile.is_open()) {
            g_logFile << "=== fullLife Session Ended ===\n";
            g_logFile.close();
        }
    }

    void Logger::Log(LogLevel level, std::string_view message, const std::source_location& loc) {
        std::scoped_lock lock(g_logMutex);

        const std::string timestamp = GetTimestamp();
        const std::string_view levelStr = LevelToString(level);

        // Plain line for file output (no ANSI codes)
        const std::string plainLine = std::format("[{}] [{}] {}\n", timestamp, levelStr, message);

        // Colored line for console output
        if (g_ansiEnabled) {
            constexpr std::string_view reset = "\x1b[0m";
            constexpr std::string_view dim = "\x1b[90m";
            std::cout << dim << "[" << timestamp << "] " << reset
                << LevelToColor(level) << "[" << levelStr << "]" << reset
                << " " << message << "\n";
        }
        else {
            std::cout << plainLine;
        }

        if (g_logFile.is_open()) {
            g_logFile << plainLine;
            if (level == LogLevel::Error || level == LogLevel::Fatal) {
                g_logFile.flush();
            }
        }
    }

} // namespace core