#pragma once

#include "config/Config.hpp"
#include "lobby/Lobby.hpp"
#include "net/Connection.hpp"

#include <csignal>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace agon::net {

/// Jednovláknový server se smyčkou poll(). Přijímá spojení, dělí příchozí data na
/// řádky a předává je lobby, odesílá Connection::out a hlídá ping a timeouty.
class Server {
public:
    Server(const Config& config, lobby::Lobby& lobby);
    ~Server();
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    /// Otevře naslouchající soket. Při chybě vrátí false a důvod v `error`.
    bool listen(std::string& error);
    /// Skutečný port (při --port 0 ho přidělí systém)
    std::uint16_t port() const { return port_; }

    /// Běží, dokud `stop` nezačne být nenulové (nastavuje ho obsluha signálu)
    void run(const volatile std::sig_atomic_t& stop);

private:
    void acceptAll(Clock::time_point now);
    void readFrom(Connection& conn, Clock::time_point now);
    void writeTo(Connection& conn, Clock::time_point now);
    void checkTimers(Clock::time_point now);
    void closeFinished(Clock::time_point now);
    void closeAll();

    const Config& config_;
    lobby::Lobby& lobby_;
    int listenFd_ = -1;
    std::uint16_t port_ = 0;
    std::vector<std::unique_ptr<Connection>> conns_;
};

} // namespace agon::net
