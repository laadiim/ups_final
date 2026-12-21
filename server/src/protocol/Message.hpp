#pragma once

#include "rules/Hex.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace agon::protocol {

/// Verze protokolu (shared/protocol.md, hlavička)
inline constexpr int kVersion = 1;

/// Nejdelší řádek včetně `\n` (§1)
inline constexpr std::size_t kMaxLine = 1024;

/// Jeden řádek rozdělený na příkaz a pole (§1). Pole se nijak neověřují.
struct Message {
    std::string command;
    std::vector<std::string> fields;
};

/// Rozdělí řádek podle mezer. Dvě mezery za sebou dají prázdné pole, které pak
/// žádný parser nepřijme (→ MALFORMED).
Message split(std::string_view line);

/// Jen tisknutelné ASCII 0x20–0x7E (§1)
bool isPrintable(std::string_view line);

/// Výsledek čtení pole: nečitelné → ERROR MALFORMED, mimo rozsah → ERROR INVALID_VALUE
enum class Parse { Ok, Malformed, Invalid };

Parse parseInt(std::string_view s, int min, int max, int& out);

/// `q,r` na ploše o poloměru `radius`
Parse parseHex(std::string_view s, int radius, Game::Rules::Hex& out);

/// `[A-Za-z0-9_-]{1,16}`
bool isNick(std::string_view s);

/// 16 malých hexadecimálních číslic (§13)
bool isDataHash(std::string_view s);

} // namespace agon::protocol
