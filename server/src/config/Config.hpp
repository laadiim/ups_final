#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace agon {

/// Parametry serveru (protokol §14). Příkazová řádka má přednost před souborem.
struct Config {
    std::string bind = "0.0.0.0";
    std::uint16_t port = 4242;
    int maxRooms = 16;
    int maxPlayers = 64;
    bool local = false;
    /// Zadáno --help: vypsat nápovědu a skončit
    bool help = false;
    std::string configFile;

    /// Načte parametry. Při chybě vrátí false a do `error` zapíše důvod.
    static bool parse(const std::vector<std::string>& args, Config& out, std::string& error);

    static std::string usage();
};

} // namespace agon
