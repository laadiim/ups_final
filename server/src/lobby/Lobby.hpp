#pragma once

#include "lobby/Room.hpp"
#include "net/Connection.hpp"
#include "protocol/Message.hpp"
#include "session/Player.hpp"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace agon::lobby {

/// Všichni hráči a místnosti serveru. Dostává řádky od smyčky poll() a rozhoduje,
/// co s nimi. Se sokety nepracuje, píše jen do Connection::out, takže jde testovat
/// bez sítě.
///
/// Hráče i místnosti vlastní jen Lobby a jen ona je ruší, vždy až po dokončení
/// zpracování zprávy (reap()). Ukazatele mezi Player, Room a Connection tak
/// během zpracování zůstávají platné.
class Lobby {
public:
    struct Settings {
        int maxRooms = 16;
        int maxPlayers = 64;
        bool local = false;
        std::string dataHash = "0000000000000000"; // §13
        std::uint64_t seed = 0;                    // základ pro semínka místností
    };

    explicit Lobby(Settings settings);

    /// Jeden přijatý řádek bez `\n` (a bez `\r`)
    void onLine(net::Connection& conn, std::string_view line, Clock::time_point now);
    /// Spojení se zavírá (pád, timeout, BYE). Volá se pro každé spojení právě jednou.
    void onDisconnect(net::Connection& conn, Clock::time_point now);
    /// Kontumace po dlouhém výpadku
    void tick(Clock::time_point now);
    /// Nejbližší okamžik, kdy má smysl volat tick()
    std::optional<Clock::time_point> nextDeadline() const;

    std::size_t playerCount() const { return players_.size(); }
    std::size_t roomCount() const { return rooms_.size(); }
    const session::Player* findPlayer(std::string_view nick) const;

private:
    void hello(net::Connection& conn, const protocol::Message& m, Clock::time_point now);
    void handle(session::Player& p, const protocol::Message& m);
    void list(session::Player& p);
    void create(session::Player& p);
    void join(session::Player& p, const protocol::Message& m);
    void leave(session::Player& p);
    void quit(session::Player& p);
    void action(session::Player& p, Room& room, const protocol::Message& m);

    Room* roomOf(const session::Player& p);
    /// Zruší čekající místnost; hráč v ní se vrací do lobby
    void closeWaitingRoom(Room& room);
    /// Odstraní dohrané místnosti a hráče, kteří už nemají spojení ani hru
    void reap();

    Settings settings_;
    std::unordered_map<std::string, std::unique_ptr<session::Player>> players_;
    std::map<int, std::unique_ptr<Room>> rooms_; // seřazené podle id kvůli ROOMS
    int nextRoomId_ = 1;
};

} // namespace agon::lobby
