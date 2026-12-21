#pragma once

// Small fixed positions like the worked examples in the GDD (C# tests/Arena.cs).
// A sparring dummy with no passive stands in wherever the document says "the
// attacker" or "the defender", so a hero's kit cannot change the numbers under
// test.

#include "rules/Board.hpp"
#include "rules/Heroes.hpp"
#include "rules/HeroState.hpp"
#include "rules/RoundState.hpp"
#include "rules/RulesConfig.hpp"
#include "rules/Terrain.hpp"

#include <algorithm>
#include <array>
#include <variant>
#include <vector>

namespace test {

using namespace Game::Rules;

inline const HeroDefinition &dummy() {
  static const HeroDefinition d{
      .id = HeroId::Ajax,
      .key = "dummy",
      .name = "Sparring dummy",
      .epithet = "of the test suite",
      .archetype = "None",
      .passive = HeroPassive::None,
      .passiveName = "None",
      .passiveText = "",
      .abilityId = "none",
      .abilityName = "None",
      .abilityText = "",
      .abilityCooldown = 99,
      .signature = UpgradeId::Wrath,
  };
  return d;
}

inline const HeroDefinition &hero(HeroId id) { return heroDefinition(id); }

struct Paint {
  Hex where;
  Terrain what;
};

/// A board open everywhere but the Omphalos, plus whatever is painted on, and
/// two heroes on it. Hero 0 takes the first turn.
class Arena {
public:
  Arena(Hex attacker, Hex defender, const std::vector<Paint> &terrain = {},
        const HeroDefinition &attackerHero = dummy(),
        const HeroDefinition &defenderHero = dummy(),
        const RulesConfig &rules = RulesConfig{})
      : heroes{HeroState(0, attackerHero, attacker, rules),
               HeroState(1, defenderHero, defender, rules)},
        round(paint(terrain, rules), heroes, 0) {}

  Arena(const Arena &) = delete;
  Arena &operator=(const Arena &) = delete;

  std::array<HeroState, 2> heroes;
  RoundState round;
  /// Error of the last step/phase/ability through the helpers below
  Error lastError = Error::None;

  std::vector<Event> begin() {
    std::vector<Event> e;
    round.beginTurn(e);
    return e;
  }

  std::vector<Event> end() {
    std::vector<Event> e;
    round.endTurn(e);
    return e;
  }

  /// End this turn and begin the next one
  std::vector<Event> passTurn() {
    std::vector<Event> e;
    round.endTurn(e);
    round.beginTurn(e);
    return e;
  }

  std::vector<Event> step(Hex h) {
    std::vector<Event> e;
    lastError = round.step(h, e);
    return e;
  }

  std::vector<Event> phase(Hex h) {
    std::vector<Event> e;
    lastError = round.phase(h, e);
    return e;
  }

  std::vector<Event> ability(Hex h) {
    std::vector<Event> e;
    lastError = round.useAbility(h, e);
    return e;
  }

private:
  static Board paint(const std::vector<Paint> &terrain, const RulesConfig &rules) {
    Board board(rules);
    for (const Paint &p : terrain)
      board.set(p.where, p.what);
    return board;
  }
};

template <class T> bool hasEvent(const std::vector<Event> &events) {
  return std::any_of(events.begin(), events.end(),
                     [](const Event &e) { return std::holds_alternative<T>(e); });
}

inline bool hasEvent(const std::vector<Event> &events, const Event &wanted) {
  return std::find(events.begin(), events.end(), wanted) != events.end();
}

} // namespace test
