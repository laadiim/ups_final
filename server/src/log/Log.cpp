#include "log/Log.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>

namespace agon::log {

namespace {

Level g_level = Level::Info;

const char* name(Level level) {
    switch (level) {
    case Level::Debug: return "DEBUG";
    case Level::Info: return "INFO ";
    case Level::Warn: return "WARN ";
    case Level::Error: return "ERROR";
    }
    return "?";
}

} // namespace

void setLevel(Level level) { g_level = level; }

void write(Level level, std::string_view message) {
    if (level < g_level) return;

    std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
    localtime_r(&now, &local);
    char stamp[20];
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &local);

    std::fprintf(stderr, "%s %s %.*s\n", stamp, name(level),
                 static_cast<int>(message.size()), message.data());
}

} // namespace agon::log
