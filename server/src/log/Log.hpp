#pragma once

#include <string_view>

namespace agon::log {

enum class Level { Debug, Info, Warn, Error };

void setLevel(Level level);

/// Zapíše řádek s časem a úrovní na stderr.
void write(Level level, std::string_view message);

inline void debug(std::string_view m) { write(Level::Debug, m); }
inline void info(std::string_view m) { write(Level::Info, m); }
inline void warn(std::string_view m) { write(Level::Warn, m); }
inline void error(std::string_view m) { write(Level::Error, m); }

} // namespace agon::log
