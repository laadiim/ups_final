#pragma once

#include "rules/Error.hpp"
#include "rules/Event.hpp"
#include "rules/Heroes.hpp"
#include "rules/Hex.hpp"
#include "rules/MatchState.hpp"
#include "rules/RulesConfig.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace Game::Rules {

// ---- Actions a player can take ----

/// Hero select (protocol §8)
struct Pick {
  HeroId hero;
};

/// One step, which may be a slice
struct Step {
  Hex to;
};

/// Winged Sandals: pass through a boulder
struct Phase {
  Hex to;
};

struct UseAbility {
  Hex target;
};

struct EndTurn {};

/// Take one upgrade from an open offer
struct Take {
  int offerId;
  UpgradeId upgrade;
};

using Action = std::variant<Pick, Step, Phase, UseAbility, EndTurn, Take>;

enum class MatchPhase : std::uint8_t {
  HeroSelect, // players pick heroes, seat 0 first
  Playing,    // a round is being fought (a shrine offer may be open)
  Upgrades,   // between rounds, both players take their upgrades
  Over,
};

/// What a slice would do (protocol PREVIEW)
struct SlicePreview {
  Hex at;
  int wound;
  int slam;
  bool fell;
  Hex enemyEnds;
};

/// The legal moves of the player who is to act (protocol OPTIONS). END_TURN is
/// always legal on your own turn, so it is not listed.
struct Options {
  std::vector<Hex> steps;
  std::vector<SlicePreview> slices; // a subset of steps
  std::vector<Hex> phases;
  bool abilityUsable = false;
  std::vector<Hex> abilityTargets;
};

struct Result {
  Error error = Error::None;
  std::vector<Event> events;
  bool ok() const { return error == Error::None; }
};

/// The rules as one object: everything a client may ask goes through apply(),
/// which either refuses with an error and changes nothing, or carries the
/// action out and returns what happened. This is the only part of the rules
/// the network layer (or the text client) needs to call.
///
/// Checks the turn order, the phase of the match and the legality of moves. The
/// state version and pausing during an outage are the network layer's job.
class Match {
public:
  explicit Match(std::uint64_t seed, const RulesConfig &rules = RulesConfig{});

  Result apply(int seat, const Action &action);

  /// QUIT, LEAVE or a long outage: the other seat wins at once
  Result forfeit(int seat);

  MatchPhase phase() const { return phase_; }
  const RulesConfig &rules() const { return rules_; }

  // ---- Hero select ----

  /// The seat that picks now
  int pickTurn() const { return pickTurn_; }
  /// Heroes the seat to pick may choose from: the playable ones, without the
  /// hero the other seat already took (no mirror matches)
  std::vector<HeroId> heroesOffered() const;
  std::optional<HeroId> pickedHero(int seat) const { return picked_[seat & 1]; }

  // ---- After hero select ----

  /// Empty during hero select
  const MatchState *state() const { return state_.get(); }
  /// The round being played or just finished, empty during hero select
  const RoundState *round() const;

  /// Offers the seat has to decide on
  std::vector<const UpgradeOffer *> openOffers(int seat) const;

  /// Seat that should act next: the picker, the active player, or the first
  /// seat with an open offer. Empty when the match is over.
  std::optional<int> seatToAct() const;

  /// What the seat may do right now. Empty unless it is their turn in a round
  /// and no shrine offer is open.
  Options options(int seat) const;

  std::optional<int> winner() const { return winner_; }
  std::optional<MatchEndReason> endReason() const { return endReason_; }

private:
  Result pick(int seat, HeroId hero);
  Result act(int seat, const Action &action);
  Result take(int seat, const Take &take);

  /// Starts the next round and its first turn
  void startRound(std::vector<Event> &events);
  /// Opens a shrine offer for every shrine claimed in `events` from `from` on
  void openShrineOffers(std::vector<Event> &events, std::size_t from);
  /// After an action: if the round is over, score it and move the match on
  void afterAction(std::vector<Event> &events);
  void endMatch(int winner, MatchEndReason reason, std::vector<Event> &events);
  void announceOffer(const UpgradeOffer &offer, std::vector<Event> &events);

  std::uint64_t seed_;
  RulesConfig rules_;
  MatchPhase phase_ = MatchPhase::HeroSelect;
  int pickTurn_ = 0;
  std::array<std::optional<HeroId>, 2> picked_;
  std::unique_ptr<MatchState> state_;
  /// Owner of every offer ever made, to tell a closed offer from an unknown one
  std::vector<std::pair<int, int>> offerOwners_; // (offer id, player)
  std::optional<int> winner_;
  std::optional<MatchEndReason> endReason_;
};

} // namespace Game::Rules
