#pragma once

#include "rules/Board.hpp"
#include "rules/Error.hpp"
#include "rules/Event.hpp"
#include "rules/HeroState.hpp"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace Game::Rules {

/// Snares and threads. They never block movement, sight or pushes (§4.5).
struct Marker {
  Hex where;
  std::string kind;
  int owner;
  bool operator==(const Marker &) const = default;
};

/// One round: a board, two heroes and strictly alternating turns with no
/// reactions or interrupts (§7.1). The turn counter is global (turn 18 is the
/// 18th turn of the round), cooldowns and parity count a hero's own turns (§7.3).
///
/// The heroes belong to the caller (MatchState keeps them across rounds), the
/// round only refers to them, so they must outlive it.
///
/// Actions return Error::None and append their events, or return an error and
/// change nothing.
class RoundState {
public:
  RoundState(Board board, std::array<HeroState, 2> &heroes, int firstPlayer);

  const Board &board() const { return board_; }
  Board &board() { return board_; }
  const RulesConfig &rules() const { return board_.rules(); }

  const std::array<HeroState, 2> &heroes() const { return heroes_; }
  std::array<HeroState, 2> &heroes() { return heroes_; }
  const HeroState &hero(int seat) const { return heroes_[seat & 1]; }
  HeroState &hero(int seat) { return heroes_[seat & 1]; }

  const std::vector<Marker> &markers() const { return markers_; }

  /// Who takes the round's first turn (§7.4)
  int firstPlayer() const { return firstPlayer_; }
  /// Global turn number, from 1, counting both players' turns
  int turn() const { return turn_; }
  int active() const { return active_; }
  /// Reset at the start of every turn (§13.1)
  int slicesUsed() const { return slicesUsed_; }
  bool abilityUsedThisTurn() const { return abilityUsedThisTurn_; }

  /// Shrine hexes and who claimed each one, if anyone
  const std::map<Hex, std::optional<int>> &shrines() const { return shrines_; }

  bool isOver() const { return isOver_; }
  std::optional<int> winner() const { return winner_; }
  std::optional<RoundEndReason> endReason() const { return endReason_; }

  HeroState &activeHero() { return heroes_[active_]; }
  const HeroState &activeHero() const { return heroes_[active_]; }
  HeroState &enemy() { return heroes_[1 - active_]; }
  const HeroState &enemy() const { return heroes_[1 - active_]; }
  HeroState &enemyOf(const HeroState &hero) { return heroes_[1 - hero.index()]; }
  const HeroState &enemyOf(const HeroState &hero) const {
    return heroes_[1 - hero.index()];
  }

  /// Turns left before the next ring falls, empty once the shore is done (§14)
  std::optional<int> turnsUntilCollapse() const;

  // ---- Turn phases (§7.1) ----

  /// Refresh: move points, cooldowns and start-of-turn effects
  void beginTurn(std::vector<Event> &events);

  /// One step of movement, which is also the basic attack (R2)
  Error step(Hex target, std::vector<Event> &events);

  /// Winged Sandals: Perseus passes through one boulder to the hex beyond, once
  /// per turn. Not a single step, so never a slice (R2).
  Error phase(Hex target, std::vector<Event> &events);

  /// The hero's active. Abilities never cost move points, only the cooldown (§7.2).
  Error useAbility(Hex target, std::vector<Event> &events);

  /// Unspent move points are lost, then the shore falls if it is due
  void endTurn(std::vector<Event> &events);

  /// Ends the round once; later calls do nothing
  void endRound(std::optional<int> winner, RoundEndReason reason,
                std::vector<Event> &events);

private:
  void tryClaimShrine(HeroState &hero, std::vector<Event> &events);
  void collapse(std::vector<Event> &events);
  void resolveDeadline(std::vector<Event> &events);

  Board board_;
  std::array<HeroState, 2> &heroes_;
  std::vector<Marker> markers_;
  int firstPlayer_;
  int turn_ = 0;
  int active_;
  int slicesUsed_ = 0;
  bool abilityUsedThisTurn_ = false;
  std::map<Hex, std::optional<int>> shrines_;
  bool isOver_ = false;
  std::optional<int> winner_;
  std::optional<RoundEndReason> endReason_;
};

} // namespace Game::Rules
