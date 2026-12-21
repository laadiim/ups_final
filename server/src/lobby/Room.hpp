#pragma once

#include "net/Connection.hpp"
#include "rules/Match.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace agon::session {
class Player;
}

namespace agon::lobby {

/// Jak dlouho se během hry čeká na vypadlého hráče (§4.3)
inline constexpr auto kGracePeriod = std::chrono::seconds(60);

/// Místnost pro dva hráče: pravidla (Game::Rules::Match) plus vše, co k nim přidává
/// síť: verzi stavu `v`, pauzu při výpadku a převod událostí na zprávy protokolu.
///
/// Místnost sama sebe nikdy neruší. Po konci zápasu jen nastaví finished() a
/// lobby ji odstraní, až se dokončí zpracování zprávy.
class Room {
public:
    Room(int id, session::Player& creator, std::uint64_t seed);

    int id() const { return id_; }
    /// Čeká na druhého hráče
    bool waiting() const { return seats_[1] == nullptr; }
    bool finished() const { return finished_; }
    /// Hra stojí, protože některý hráč je bez spojení
    bool paused() const;
    int playerCount() const { return waiting() ? 1 : 2; }
    session::Player* seat(int seat) const { return seats_[seat & 1]; }
    /// 0 nebo 1, -1 pokud hráč v místnosti není
    int seatOf(const session::Player& player) const;
    int boardRadius() const { return match_.rules().boardRadius; }

    /// Druhý hráč přišel: JOINED, OPPONENT_JOINED a začátek výběru hrdinů (§6, §8)
    void join(session::Player& player);

    /// PICK, STEP, PHASE, ABILITY, END_TURN nebo TAKE. `version` chybí jen u TAKE.
    void act(session::Player& player, std::optional<int> version,
             const Game::Rules::Action& action);

    /// LEAVE nebo QUIT během hry: kontumační prohra (§11)
    void forfeit(session::Player& player);

    /// Hráč ztratil spojení během hry; Player::goneAt už je nastaveno
    void onOffline(session::Player& player);
    /// Hráč se vrátil (nebo převzal relaci jiným spojením). Pošle mu stav (§4.4).
    void onOnline(session::Player& player, bool wasOffline, Clock::time_point now);

    /// Kontroluje dlouhodobý výpadek (§4.3)
    void tick(Clock::time_point now);

private:
    /// Rozešle výsledek úspěšné akce: bloky EVENTS, zprávy zápasu, OPTIONS
    void dispatch(const std::vector<Game::Rules::Event>& events);
    /// Pošle OPTIONS hráči `seat`, pokud je na tahu a smí jednat
    void sendOptions(int seat);
    void sendBoth(std::string_view line);
    void sendBoth(const std::vector<std::string>& lines);

    std::vector<std::string> snapshot() const;
    std::vector<std::string> playerLines() const;
    std::string pickTurnLine() const;
    std::string matchEndedLine(int winner, Game::Rules::MatchEndReason reason) const;

    int id_;
    std::array<session::Player*, 2> seats_{};
    Game::Rules::Match match_;
    /// Verze stavu (§9.1), zvyšuje se při každé změně
    int version_ = 0;
    bool finished_ = false;
};

} // namespace agon::lobby
