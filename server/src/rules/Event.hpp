#pragma once

#include "rules/Heroes.hpp"
#include "rules/Hex.hpp"
#include "rules/Upgrades.hpp"

#include <cstdint>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

namespace Game::Rules {

enum class RoundEndReason : std::uint8_t { Knockout, Deadline, Draw };

enum class MatchEndReason : std::uint8_t {
  Rounds,  // a player won the rounds the match needs
  Forfeit, // QUIT, LEAVE or a long outage
};

enum class OfferReason : std::uint8_t { Shrine, RoundWon, KnockedOut };

// Everything the rules do, as a flat list in the order it happened. The client
// animates from these instead of diffing state. `hero`, `seat` and `player` are
// all a seat, 0 or 1.

// ---- Round ----

struct TurnBegan {
  int hero;
  int turn;
  int movePoints;
  bool operator==(const TurnBegan &) const = default;
};

struct TurnEnded {
  int hero;
  int turn;
  bool operator==(const TurnEnded &) const = default;
};

/// A step, or a dash (cost 0)
struct Stepped {
  int hero;
  Hex from;
  Hex to;
  int cost;
  bool operator==(const Stepped &) const = default;
};

struct Sliced {
  int attacker;
  int defender;
  int raw;
  bool operator==(const Sliced &) const = default;
};

struct AbilityUsed {
  int hero;
  std::string_view abilityId;
  Hex target;
  bool operator==(const AbilityUsed &) const = default;
};

/// Perseus passed through a boulder
struct Phased {
  int hero;
  Hex from;
  Hex through;
  Hex to;
  int cost;
  bool operator==(const Phased &) const = default;
};

/// Gorgon's Gaze: zero move points next turn
struct Petrified {
  int hero;
  bool operator==(const Petrified &) const = default;
};

struct Pushed {
  int hero;
  Hex from;
  Hex to;
  int hexes;
  bool operator==(const Pushed &) const = default;
};

/// A push that could not be spent became damage (R5)
struct Slammed {
  int hero;
  Hex into;
  int damage;
  bool operator==(const Slammed &) const = default;
};

/// Pushed into a chasm (or standing on a falling ring), and put back on the
/// nearest free hex (R8)
struct Fell {
  int hero;
  Hex into;
  Hex landedOn;
  bool operator==(const Fell &) const = default;
};

/// Result of the damage pipeline: raw damage, slam or chasm damage on top, the
/// wound after defences, and the health left
struct Damaged {
  int hero;
  int raw;
  int extra;
  int wound;
  int healthAfter;
  bool operator==(const Damaged &) const = default;
};

struct ShrineClaimed {
  int hero;
  Hex where;
  bool operator==(const ShrineClaimed &) const = default;
};

struct RingCollapsed {
  int radius;
  std::vector<Hex> hexes;
  bool operator==(const RingCollapsed &) const = default;
};

/// Achilles' parity at the start of his turn
struct ParityFlipped {
  int hero;
  bool inHeel;
  bool operator==(const ParityFlipped &) const = default;
};

struct RoundEnded {
  std::optional<int> winner; // empty for a draw
  RoundEndReason reason;
  bool operator==(const RoundEnded &) const = default;
};

// ---- Match ----

struct HeroPicked {
  int seat;
  HeroId hero;
  bool operator==(const HeroPicked &) const = default;
};

struct RoundStarted {
  int round;
  int firstPlayer;
  bool operator==(const RoundStarted &) const = default;
};

/// A player is offered upgrades. Only that player should see the choices.
struct OfferOpened {
  int offerId;
  int player;
  int picks;
  OfferReason reason;
  std::vector<UpgradeId> choices;
  bool operator==(const OfferOpened &) const = default;
};

struct UpgradeTaken {
  int player;
  int offerId;
  UpgradeId upgrade;
  bool operator==(const UpgradeTaken &) const = default;
};

struct MatchEnded {
  int winner;
  MatchEndReason reason;
  bool operator==(const MatchEnded &) const = default;
};

using Event =
    std::variant<TurnBegan, TurnEnded, Stepped, Sliced, AbilityUsed, Phased,
                 Petrified, Pushed, Slammed, Fell, Damaged, ShrineClaimed,
                 RingCollapsed, ParityFlipped, RoundEnded, HeroPicked,
                 RoundStarted, OfferOpened, UpgradeTaken, MatchEnded>;

} // namespace Game::Rules
