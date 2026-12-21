#include "config/Config.hpp"
#include "lobby/Lobby.hpp"
#include "log/Log.hpp"
#include "net/Server.hpp"

#include <csignal>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace {

volatile std::sig_atomic_t stopRequested = 0;

extern "C" void onSignal(int) { stopRequested = 1; }

} // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);

    agon::Config config;
    std::string error;
    if (!agon::Config::parse(args, config, error)) {
        std::fprintf(stderr, "%s\n%s\n", error.c_str(), agon::Config::usage().c_str());
        return 2;
    }
    if (config.help) {
        std::printf("%s\n", agon::Config::usage().c_str());
        return 0;
    }

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    std::signal(SIGPIPE, SIG_IGN);

    agon::lobby::Lobby::Settings settings;
    settings.maxRooms = config.maxRooms;
    settings.maxPlayers = config.maxPlayers;
    settings.local = config.local;
    // TODO: otisk sdílených dat (§13), až budou soubory v shared/data
    settings.dataHash = "0000000000000000";
    std::random_device device;
    settings.seed = (std::uint64_t(device()) << 32) | device();

    agon::lobby::Lobby lobby(settings);
    agon::net::Server server(config, lobby);
    if (!server.listen(error)) {
        agon::log::error(error);
        return 1;
    }

    // Klient, který server spustil sám (§7), čte port ze standardního výstupu
    if (config.local) {
        std::printf("PORT %u\n", unsigned(server.port()));
        std::fflush(stdout);
    }

    agon::log::info("agon-server na " + (config.local ? std::string("127.0.0.1") : config.bind)
                    + ":" + std::to_string(server.port()) + ", místností "
                    + std::to_string(config.maxRooms) + ", hráčů "
                    + std::to_string(config.maxPlayers) + (config.local ? ", lokální režim" : ""));

    server.run(stopRequested);
    agon::log::info("server ukončen");
    return 0;
}
