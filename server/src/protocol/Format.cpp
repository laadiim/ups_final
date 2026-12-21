#include "protocol/Format.hpp"

#include "rules/Heroes.hpp"
#include "rules/MatchState.hpp"
#include "rules/RoundState.hpp"
#include "rules/Upgrades.hpp"

#include <type_traits>
#include <variant>

namespace agon::protocol {

using namespace Game::Rules;

// ---- Line ----

Line& Line::operator<<(std::string_view field) {
    text_ += ' ';
    text_ += field;
    return *this;
}

Line& Line::operator<<(int field) { return *this << std::string_view(std::to_string(field)); }

Line& Line::operator<<(Hex field) { return *this << std::string_view(field.toString()); }

// ---- Typy ----

std::string_view flag(bool value) { return value ? "1" : "0"; }

std::string opt(std::optional<int> value) { return value ? std::to_string(*value) : "-"; }

namespace {

template <typename T, typename F>
std::string list(const std::vector<T>& items, F format) {
    if (items.empty()) return "-";
    std::string out;
    for (const T& item : items) {
        if (!out.empty()) out += ';';
        out += format(item);
    }
    return out;
}

char terrainChar(Terrain t) {
    switch (t) {
    case Terrain::Open: return '.';
    case Terrain::Scree: return 's';
    case Terrain::Boulder: return 'b';
    case Terrain::Chasm: return 'c';
    case Terrain::Shrine: return 'h';
    case Terrain::Omphalos: return 'o';
    }
    return 'c';
}

std::string_view phaseKey(MatchPhase phase) {
    switch (phase) {
    case MatchPhase::HeroSelect: return "select";
    case MatchPhase::Playing: return "playing";
    case MatchPhase::Upgrades: return "upgrades";
    case MatchPhase::Over: return "over";
    }
    return "over";
}

std::string_view parityKey(const HeroState& hero) {
    if (hero.inHeel()) return "heel";
    if (hero.inIchor()) return "ichor";
    return "-";
}

} // namespace

std::string hexList(const std::vector<Hex>& hexes) {
    return list(hexes, [](Hex h) { return h.toString(); });
}

std::string heroList(const std::vector<HeroId>& heroes) {
    return list(heroes, [](HeroId id) { return std::string(heroKey(id)); });
}

std::string upgradeList(const std::vector<UpgradeId>& upgrades) {
    return list(upgrades, [](UpgradeId id) { return std::string(upgradeKey(id)); });
}

std::string_view heroKey(HeroId id) { return heroDefinition(id).key; }

std::string_view upgradeKey(UpgradeId id) { return upgradeDefinition(id).key; }

std::string_view reasonKey(RoundEndReason reason) {
    switch (reason) {
    case RoundEndReason::Knockout: return "knockout";
    case RoundEndReason::Deadline: return "deadline";
    case RoundEndReason::Draw: return "draw";
    }
    return "draw";
}

std::string_view reasonKey(MatchEndReason reason) {
    return reason == MatchEndReason::Rounds ? "rounds" : "forfeit";
}

std::string_view reasonKey(OfferReason reason) {
    switch (reason) {
    case OfferReason::Shrine: return "shrine";
    case OfferReason::RoundWon: return "round_won";
    case OfferReason::KnockedOut: return "knocked_out";
    }
    return "shrine";
}

// ---- Události ----

std::optional<std::string> eventLine(const Event& event) {
    return std::visit(
        [](const auto& e) -> std::optional<std::string> {
            using T = std::decay_t<decltype(e)>;
            if constexpr (std::is_same_v<T, TurnBegan>)
                return Line("EV") << "turn_began" << e.hero << e.turn << e.movePoints;
            else if constexpr (std::is_same_v<T, TurnEnded>)
                return Line("EV") << "turn_ended" << e.hero << e.turn;
            else if constexpr (std::is_same_v<T, ParityFlipped>)
                return Line("EV") << "parity" << e.hero << flag(e.inHeel);
            else if constexpr (std::is_same_v<T, Stepped>)
                return Line("EV") << "stepped" << e.hero << e.from << e.to << e.cost;
            else if constexpr (std::is_same_v<T, Phased>)
                return Line("EV") << "phased" << e.hero << e.from << e.through << e.to << e.cost;
            else if constexpr (std::is_same_v<T, Sliced>)
                return Line("EV") << "sliced" << e.attacker << e.defender << e.raw;
            else if constexpr (std::is_same_v<T, AbilityUsed>)
                return Line("EV") << "ability" << e.hero << e.abilityId << e.target;
            else if constexpr (std::is_same_v<T, Petrified>)
                return Line("EV") << "petrified" << e.hero;
            else if constexpr (std::is_same_v<T, Pushed>)
                return Line("EV") << "pushed" << e.hero << e.from << e.to << e.hexes;
            else if constexpr (std::is_same_v<T, Slammed>)
                return Line("EV") << "slammed" << e.hero << e.into << e.damage;
            else if constexpr (std::is_same_v<T, Fell>)
                return Line("EV") << "fell" << e.hero << e.into << e.landedOn;
            else if constexpr (std::is_same_v<T, Damaged>)
                return Line("EV") << "damaged" << e.hero << e.raw << e.extra << e.wound
                                  << e.healthAfter;
            else if constexpr (std::is_same_v<T, ShrineClaimed>)
                return Line("EV") << "shrine_claimed" << e.hero << e.where;
            else if constexpr (std::is_same_v<T, RingCollapsed>)
                return Line("EV") << "ring_collapsed" << e.radius << hexList(e.hexes);
            else if constexpr (std::is_same_v<T, RoundEnded>)
                return Line("EV") << "round_ended" << opt(e.winner) << reasonKey(e.reason);
            else
                return std::nullopt;
        },
        event);
}

// ---- Chyby ----

Refusal refusal(Error error) {
    switch (error) {
    case Error::None: return {false, "INTERNAL"}; // nenastane, volá se jen při chybě
    case Error::WrongPhase: return {false, "BAD_STATE"};
    case Error::NotYourTurn: return {false, "NOT_YOUR_TURN"};
    case Error::RoundOver: return {false, "ROUND_OVER"};
    case Error::HeroUnavailable: return {false, "HERO_UNAVAILABLE"};
    case Error::OfferPending: return {false, "OFFER_PENDING"};
    case Error::UnknownOffer: return {false, "UNKNOWN_OFFER"};
    case Error::OfferClosed: return {true, "OFFER_CLOSED"};
    case Error::NotOffered: return {false, "NOT_OFFERED"};
    case Error::IllegalStep: return {false, "ILLEGAL_STEP"};
    case Error::IllegalPhase: return {false, "ILLEGAL_PHASE"};
    case Error::AbilityUnavailable: return {false, "ABILITY_UNAVAILABLE"};
    case Error::IllegalTarget: return {false, "ILLEGAL_TARGET"};
    }
    return {false, "BAD_STATE"};
}

// ---- Bloky ----

std::string playerLine(int seat, const SeatInfo& info) {
    return Line("PLAYER") << seat << info.nick << (info.online ? "online" : "offline");
}

std::vector<std::string> snapshotBlock(const Match& match, int version,
                                       const std::array<SeatInfo, 2>& seats) {
    const MatchState* state = match.state();
    const RoundState* round = match.round();
    if (!state || !round) return {};

    std::vector<std::string> out;
    out.push_back(Line("SNAPSHOT_BEGIN") << version);
    out.push_back(Line("MATCH") << state->roundNumber() << state->roundsWon()[0]
                                << state->roundsWon()[1] << match.rules().roundWins
                                << phaseKey(match.phase()));
    for (int seat : {0, 1}) out.push_back(playerLine(seat, seats[seat]));

    const Board& board = round->board();
    std::string terrain;
    terrain.reserve(board.count());
    for (Hex h : board.hexes()) terrain += terrainChar(board.at(h));
    out.push_back(Line("BOARD") << board.radius() << board.survivingRadius() << terrain);

    out.push_back(Line("TURN") << round->turn() << round->active() << round->slicesUsed()
                               << match.rules().sliceCap << flag(round->abilityUsedThisTurn())
                               << opt(round->turnsUntilCollapse()));

    for (const HeroState& hero : state->heroes())
        out.push_back(Line("HERO") << hero.index() << heroKey(hero.definition().id)
                                   << hero.position << hero.health << hero.maxHealth() << hero.mp
                                   << hero.mpPerTurn() << hero.cooldownRemaining
                                   << hero.abilityCooldown() << hero.abilityRange()
                                   << parityKey(hero) << flag(hero.affectedByGorgonsGaze)
                                   << upgradeList(hero.upgrades()));

    for (const auto& [where, owner] : round->shrines())
        out.push_back(Line("SHRINE") << where << opt(owner));
    for (const Marker& m : round->markers())
        out.push_back(Line("MARKER") << m.where << m.kind << m.owner);

    out.emplace_back("SNAPSHOT_END");
    return out;
}

std::vector<std::string> optionsBlock(const Options& o, int version) {
    std::vector<Hex> slices;
    for (const SlicePreview& s : o.slices) slices.push_back(s.at);

    std::vector<std::string> out;
    out.push_back(Line("OPTIONS_BEGIN") << version);
    out.push_back(Line("STEPS") << hexList(o.steps));
    out.push_back(Line("SLICES") << hexList(slices));
    for (const SlicePreview& s : o.slices)
        out.push_back(Line("PREVIEW") << s.at << s.wound << s.slam << flag(s.fell) << s.enemyEnds);
    out.push_back(Line("PHASES") << hexList(o.phases));
    out.push_back(Line("ABILITY") << flag(o.abilityUsable) << hexList(o.abilityTargets));
    out.emplace_back("OPTIONS_END");
    return out;
}

} // namespace agon::protocol
