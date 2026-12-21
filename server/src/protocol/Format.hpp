#pragma once

#include "rules/Error.hpp"
#include "rules/Event.hpp"
#include "rules/Hex.hpp"
#include "rules/Match.hpp"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace agon::protocol {

/// Skládá řádek zprávy: příkaz a pole oddělená jednou mezerou.
class Line {
public:
    explicit Line(std::string_view command) : text_(command) {}

    Line& operator<<(std::string_view field);
    Line& operator<<(const std::string& field) { return *this << std::string_view(field); }
    Line& operator<<(const char* field) { return *this << std::string_view(field); }
    Line& operator<<(int field);
    Line& operator<<(Game::Rules::Hex field);

    const std::string& str() const { return text_; }
    operator std::string() const { return text_; }
    /// Platí, dokud Line žije; stačí na předání do send()
    operator std::string_view() const { return text_; }

private:
    std::string text_;
};

std::string_view flag(bool value);
std::string opt(std::optional<int> value);
std::string hexList(const std::vector<Game::Rules::Hex>& hexes);
std::string heroList(const std::vector<Game::Rules::HeroId>& heroes);
std::string upgradeList(const std::vector<Game::Rules::UpgradeId>& upgrades);

std::string_view heroKey(Game::Rules::HeroId id);
std::string_view upgradeKey(Game::Rules::UpgradeId id);
std::string_view reasonKey(Game::Rules::RoundEndReason reason);
std::string_view reasonKey(Game::Rules::MatchEndReason reason);
std::string_view reasonKey(Game::Rules::OfferReason reason);

/// Řádek `EV …` (§9.2) pro událost kola. Události zápasu (HeroPicked, OfferOpened,
/// …) mají vlastní zprávy a vrací se pro ně nic.
std::optional<std::string> eventLine(const Game::Rules::Event& event);

/// Jak se chyba pravidel pošle klientovi (§12.3)
struct Refusal {
    bool fail;             // FAIL (bez prohřešku), jinak ERROR
    std::string_view code;
};
Refusal refusal(Game::Rules::Error error);

/// Hráč, jak ho zná místnost; pro řádky PLAYER
struct SeatInfo {
    std::string nick;
    bool online = true;
};

std::string playerLine(int seat, const SeatInfo& info);

/// Blok SNAPSHOT (§9.1). Prázdný, dokud se nehraje první kolo.
std::vector<std::string> snapshotBlock(const Game::Rules::Match& match, int version,
                                       const std::array<SeatInfo, 2>& seats);

/// Blok OPTIONS (§9.3)
std::vector<std::string> optionsBlock(const Game::Rules::Options& options, int version);

} // namespace agon::protocol
