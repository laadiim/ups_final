#include "lobby/Lobby.hpp"

#include "log/Log.hpp"
#include "protocol/Format.hpp"
#include "rules/Random.hpp"

#include <climits>
#include <utility>

namespace agon::lobby {

using protocol::Line;
using protocol::Message;
using protocol::Parse;
using session::Player;

namespace {

bool isOneOf(std::string_view command, std::initializer_list<std::string_view> names) {
    for (std::string_view n : names)
        if (command == n) return true;
    return false;
}

/// ERROR podle toho, proč se pole nepodařilo přečíst
void rejectField(Player& p, Parse result) {
    p.error(result == Parse::Malformed ? "MALFORMED" : "INVALID_VALUE");
}

} // namespace

Lobby::Lobby(Settings settings) : settings_(std::move(settings)) {}

const Player* Lobby::findPlayer(std::string_view nick) const {
    auto it = players_.find(std::string(nick));
    return it == players_.end() ? nullptr : it->second.get();
}

Room* Lobby::roomOf(const Player& p) {
    if (!p.roomId) return nullptr;
    auto it = rooms_.find(*p.roomId);
    return it == rooms_.end() ? nullptr : it->second.get();
}

// ---- Vstup ze sítě ----

void Lobby::onLine(net::Connection& conn, std::string_view line, Clock::time_point now) {
    if (conn.closing || conn.dead) return;

    // Rámování (§1): dlouhý řádek nebo netisknutelný znak ukončí spojení hned
    if (line.size() + 1 > protocol::kMaxLine || !protocol::isPrintable(line)) {
        log::warn(session::describe(conn) + ": BYE PROTOCOL, "
                  + (line.size() + 1 > protocol::kMaxLine ? "příliš dlouhý řádek"
                                                          : "netisknutelný znak"));
        conn.bye("PROTOCOL");
        return;
    }
    if (line.empty()) return;

    const Message m = protocol::split(line);
    if (!conn.player)
        hello(conn, m, now);
    else
        handle(*conn.player, m);
    reap();
}

void Lobby::onDisconnect(net::Connection& conn, Clock::time_point now) {
    Player* p = conn.player;
    if (!p) return;
    conn.player = nullptr;
    p->conn = nullptr;

    if (Room* room = roomOf(*p)) {
        if (!room->waiting() && !room->finished()) {
            // Během hry se na hráče čeká (§4.3)
            p->goneAt = now + kGracePeriod;
            log::info(p->nick() + " ztratil spojení, hra pozastavena");
            room->onOffline(*p);
            return;
        }
        if (room->waiting()) closeWaitingRoom(*room);
    }
    log::info(p->nick() + " odpojen");
    reap(); // hráč bez spojení a bez hry zanikne
}

void Lobby::tick(Clock::time_point now) {
    for (auto& [id, room] : rooms_) room->tick(now);
    reap();
}

std::optional<Clock::time_point> Lobby::nextDeadline() const {
    std::optional<Clock::time_point> next;
    for (const auto& [nick, p] : players_)
        if (p->goneAt && (!next || *p->goneAt < *next)) next = p->goneAt;
    return next;
}

// ---- HELLO (§4.1) ----

void Lobby::hello(net::Connection& conn, const Message& m, Clock::time_point now) {
    // Cokoli jiného než platný HELLO jako první zpráva → okamžité odpojení
    int version = 0;
    if (m.command != "HELLO" || m.fields.size() != 3
        || protocol::parseInt(m.fields[0], 0, INT_MAX, version) != Parse::Ok
        || !protocol::isDataHash(m.fields[1]) || !protocol::isNick(m.fields[2])) {
        log::warn(session::describe(conn) + ": BYE PROTOCOL, první zpráva není platný HELLO");
        conn.bye("PROTOCOL");
        return;
    }
    if (version != protocol::kVersion) {
        log::warn(session::describe(conn) + ": FAIL VERSION_MISMATCH, odpojuji");
        conn.send(Line("FAIL VERSION_MISMATCH") << protocol::kVersion);
        conn.close();
        return;
    }
    if (m.fields[1] != settings_.dataHash) {
        log::warn(session::describe(conn) + ": FAIL DATA_MISMATCH, odpojuji");
        conn.send(Line("FAIL DATA_MISMATCH") << settings_.dataHash);
        conn.close();
        return;
    }

    const std::string& nick = m.fields[2];
    auto it = players_.find(nick);

    // Nový hráč
    if (it == players_.end()) {
        if (static_cast<int>(players_.size()) >= settings_.maxPlayers) {
            log::warn(session::describe(conn) + ": FAIL SERVER_FULL, odpojuji");
            conn.send("FAIL SERVER_FULL");
            conn.close();
            return;
        }
        auto player = std::make_unique<Player>(nick);
        player->conn = &conn;
        conn.player = player.get();
        players_.emplace(nick, std::move(player));
        conn.send("WELCOME lobby");
        log::info(nick + " přihlášen");
        return;
    }

    // Přezdívka už existuje: převzetí relace (§4.1), po výpadku i obnovení hry
    Player& p = *it->second;
    const bool wasOffline = !p.online();
    if (p.conn) {
        p.conn->player = nullptr; // jeho onDisconnect už nesmí sahat na hráče
        p.conn->bye("REPLACED");
    }
    p.conn = &conn;
    conn.player = &p;
    p.goneAt.reset();

    Room* room = roomOf(p);
    if (room && !room->waiting() && !room->finished()) {
        conn.send(Line("WELCOME game") << room->id() << room->seatOf(p));
        log::info(p.nick() + (wasOffline ? " se vrátil do hry" : " převzal relaci ve hře"));
        room->onOnline(p, wasOffline, now);
        return;
    }
    if (room && room->waiting()) closeWaitingRoom(*room);
    conn.send("WELCOME lobby");
    log::info(p.nick() + " převzal relaci");
}

// ---- Příkazy přihlášeného hráče ----

void Lobby::handle(Player& p, const Message& m) {
    const std::string& c = m.command;
    const bool noFields = m.fields.empty();

    if (c == "PONG") {
        if (!noFields) p.error("MALFORMED");
        return; // odpověď na PING, sama odpověď nedostává
    }
    if (c == "HELLO") return p.error("BAD_STATE");
    if (c == "QUIT") return noFields ? quit(p) : p.error("MALFORMED");

    if (isOneOf(c, {"LIST", "CREATE", "JOIN", "LOCAL"})) {
        if (p.roomId) return p.error("BAD_STATE");
        if (c == "JOIN") return join(p, m);
        if (!noFields) return p.error("MALFORMED");
        // TODO: lokální hra (§7). Zatím ji server neumí ani s --local.
        if (c == "LOCAL" || settings_.local) return p.fail("LOCAL_ONLY");
        return c == "LIST" ? list(p) : create(p);
    }

    if (c == "LEAVE") {
        if (!p.roomId) return p.error("BAD_STATE");
        return noFields ? leave(p) : p.error("MALFORMED");
    }

    if (isOneOf(c, {"PICK", "STEP", "PHASE", "ABILITY", "END_TURN", "TAKE"})) {
        Room* room = roomOf(p);
        if (!room || room->waiting()) return p.error("BAD_STATE");
        return action(p, *room, m);
    }

    p.error("UNKNOWN_COMMAND");
}

void Lobby::list(Player& p) {
    // Seznam je jediný řádek, takže se do něj všechny místnosti vejít nemusí (§6). Čekající
    // jdou první: do hraných se vstoupit nedá, takže chybět mohou spíš ony.
    constexpr std::size_t kMaxList = protocol::kMaxLine - std::string_view("ROOMS \n").size();
    std::string joined;
    for (const bool waiting : {true, false}) {
        for (const auto& [id, room] : rooms_) {
            if (room->finished() || room->waiting() != waiting) continue;
            const std::string item = std::to_string(id) + "," + std::to_string(room->playerCount())
                                     + "," + (waiting ? "waiting" : "playing") + ","
                                     + room->seat(0)->nick();
            if (joined.size() + 1 + item.size() > kMaxList) continue;
            joined += (joined.empty() ? "" : ";") + item;
        }
    }
    p.send(Line("ROOMS") << (joined.empty() ? "-" : joined));
}

void Lobby::create(Player& p) {
    if (static_cast<int>(rooms_.size()) >= settings_.maxRooms) return p.fail("ROOM_LIMIT");
    const int id = nextRoomId_++;
    const std::uint64_t seed =
        Game::Rules::mixSeed({settings_.seed, static_cast<std::uint64_t>(id)});
    rooms_.emplace(id, std::make_unique<Room>(id, p, seed)); // pošle JOINED
    log::info(p.nick() + " založil místnost " + std::to_string(id));
}

void Lobby::join(Player& p, const Message& m) {
    if (m.fields.size() != 1) return p.error("MALFORMED");
    if (settings_.local) return p.fail("LOCAL_ONLY");
    int id = 0;
    if (Parse r = protocol::parseInt(m.fields[0], 1, INT_MAX, id); r != Parse::Ok)
        return rejectField(p, r);

    auto it = rooms_.find(id);
    if (it == rooms_.end() || it->second->finished()) return p.fail("NO_SUCH_ROOM");
    if (!it->second->waiting()) return p.fail("ROOM_FULL");
    it->second->join(p); // pošle JOINED a začne výběr hrdinů
}

void Lobby::leave(Player& p) {
    Room* room = roomOf(p);
    p.send("LEFT");
    if (!room) {
        p.roomId.reset();
        return;
    }
    if (room->waiting())
        closeWaitingRoom(*room);
    else
        room->forfeit(p); // kontumace; místnost uklidí reap()
}

void Lobby::quit(Player& p) {
    // Přímá odpověď jde první; MATCH_ENDED pak dostane už jen soupeř
    net::Connection* conn = p.conn;
    conn->bye("QUIT");
    conn->player = nullptr;
    p.conn = nullptr; // bez spojení a bez hry → reap() hráče zruší

    if (Room* room = roomOf(p)) {
        if (room->waiting())
            closeWaitingRoom(*room);
        else
            room->forfeit(p);
    }
    log::info(p.nick() + " odešel");
}

void Lobby::action(Player& p, Room& room, const Message& m) {
    using namespace Game::Rules;
    const std::string& c = m.command;
    const auto& f = m.fields;

    if (c == "TAKE") {
        if (f.size() != 2) return p.error("MALFORMED");
        int offer = 0;
        if (Parse r = protocol::parseInt(f[0], 0, INT_MAX, offer); r != Parse::Ok)
            return rejectField(p, r);
        const std::optional<UpgradeId> upgrade = findUpgrade(f[1]);
        if (!upgrade) return p.error("INVALID_VALUE");
        return room.act(p, std::nullopt, Take{offer, *upgrade});
    }

    if (f.size() != (c == "END_TURN" ? 1u : 2u)) return p.error("MALFORMED");
    int version = 0;
    if (Parse r = protocol::parseInt(f[0], 0, INT_MAX, version); r != Parse::Ok)
        return rejectField(p, r);

    if (c == "END_TURN") return room.act(p, version, EndTurn{});
    if (c == "PICK") {
        const std::optional<HeroId> hero = findHero(f[1]);
        if (!hero) return p.error("INVALID_VALUE");
        return room.act(p, version, Pick{*hero});
    }

    Hex target;
    if (Parse r = protocol::parseHex(f[1], room.boardRadius(), target); r != Parse::Ok)
        return rejectField(p, r);
    if (c == "STEP") return room.act(p, version, Step{target});
    if (c == "PHASE") return room.act(p, version, Phase{target});
    room.act(p, version, UseAbility{target});
}

// ---- Úklid ----

void Lobby::closeWaitingRoom(Room& room) {
    if (Player* creator = room.seat(0)) creator->roomId.reset();
    log::info("místnost " + std::to_string(room.id()) + " zrušena");
    rooms_.erase(room.id()); // `room` od teď neplatí
}

void Lobby::reap() {
    for (auto it = rooms_.begin(); it != rooms_.end();) {
        if (!it->second->finished()) {
            ++it;
            continue;
        }
        // Po MATCH_ENDED jsou oba hráči v lobby (§11)
        for (int seat : {0, 1})
            if (Player* p = it->second->seat(seat)) {
                p->roomId.reset();
                p->goneAt.reset();
            }
        it = rooms_.erase(it);
    }
    for (auto it = players_.begin(); it != players_.end();) {
        if (!it->second->online() && !it->second->roomId)
            it = players_.erase(it);
        else
            ++it;
    }
}

} // namespace agon::lobby
