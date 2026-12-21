#include "config/Config.hpp"

#include <charconv>
#include <fstream>
#include <sstream>

namespace agon {

namespace {

bool parseInt(const std::string& s, long min, long max, long& out) {
    long value = 0;
    auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{} || end != s.data() + s.size()) return false;
    if (value < min || value > max) return false;
    out = value;
    return true;
}

/// Jedna volba `name value`; společné pro příkazovou řádku i konfigurační soubor.
bool apply(Config& cfg, const std::string& name, const std::string& value, std::string& error) {
    long n = 0;
    if (name == "bind") {
        cfg.bind = value;
    } else if (name == "port") {
        if (!parseInt(value, 0, 65535, n)) { error = "neplatný port: " + value; return false; }
        cfg.port = static_cast<std::uint16_t>(n);
    } else if (name == "max-rooms") {
        if (!parseInt(value, 1, 10000, n)) { error = "neplatný max-rooms: " + value; return false; }
        cfg.maxRooms = static_cast<int>(n);
    } else if (name == "max-players") {
        if (!parseInt(value, 2, 100000, n)) { error = "neplatný max-players: " + value; return false; }
        cfg.maxPlayers = static_cast<int>(n);
    } else {
        error = "neznámá volba: " + name;
        return false;
    }
    return true;
}

/// Soubor ve tvaru `volba hodnota` na řádek; `#` uvozuje komentář.
bool loadFile(Config& cfg, const std::string& path, std::string& error) {
    std::ifstream in(path);
    if (!in) { error = "nelze otevřít " + path; return false; }

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (auto hash = line.find('#'); hash != std::string::npos) line.erase(hash);

        std::istringstream words(line);
        std::string name, value, extra;
        if (!(words >> name)) continue;
        if (!(words >> value) || (words >> extra)) {
            error = path + ":" + std::to_string(lineNo) + ": očekáváno `volba hodnota`";
            return false;
        }
        if (!apply(cfg, name, value, error)) {
            error = path + ":" + std::to_string(lineNo) + ": " + error;
            return false;
        }
    }
    return true;
}

} // namespace

bool Config::parse(const std::vector<std::string>& args, Config& out, std::string& error) {
    // Nejdřív najít --config, aby příkazová řádka mohla soubor přebít.
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == "--config") out.configFile = args[i + 1];
    if (!out.configFile.empty() && !loadFile(out, out.configFile, error)) return false;

    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg == "--local") { out.local = true; continue; }
        if (arg == "--help" || arg == "-h") { out.help = true; continue; }
        if (arg.rfind("--", 0) != 0) { error = "neočekávaný argument: " + arg; return false; }
        if (i + 1 >= args.size()) { error = "chybí hodnota pro " + arg; return false; }

        const std::string& value = args[++i];
        if (arg == "--config") continue;
        if (!apply(out, arg.substr(2), value, error)) return false;
    }

    if (out.local) out.bind = "127.0.0.1"; // protokol §7: lokální server jen na loopbacku
    return true;
}

std::string Config::usage() {
    return "použití: agon-server [--bind <ip>] [--port <n>] [--max-rooms <n>] "
           "[--max-players <n>] [--config <soubor>] [--local] [--help]\n"
           "  --bind <ip>          adresa IPv4, na které server naslouchá (výchozí 0.0.0.0)\n"
           "  --port <n>           port 0–65535, 0 = přidělí systém (výchozí 4242)\n"
           "  --max-rooms <n>      nejvýše místností, 1–10000 (výchozí 16)\n"
           "  --max-players <n>    nejvýše hráčů v lobby i ve hře, 2–100000 (výchozí 64)\n"
           "  --config <soubor>    soubor s řádky `volba hodnota` (např. `port 4242`);\n"
           "                       příkazová řádka má přednost\n"
           "  --local              lokální režim (protokol §7), jen 127.0.0.1\n"
           "  --help, -h           vypíše tuto nápovědu";
}

} // namespace agon
