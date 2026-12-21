#pragma once

#include "rules/Board.hpp"
#include "rules/Event.hpp"
#include "rules/HeroState.hpp"
#include "rules/Hex.hpp"
#include "rules/RulesConfig.hpp"

#include <vector>

namespace Game::Rules {
class RoundState;
}

/// The damage pipeline of R9 and §13.3. The order matters: the push is computed
/// from raw damage, so armour never shortens a push and slam damage never
/// extends one.
namespace Game::Rules::Combat {

/// The full result of one hit, computed without changing anything. Also what
/// the damage preview of a slice shows.
struct DamageOutcome {
  int raw;       // damage of the source
  int pushHexes; // hexes actually travelled
  int slam;      // damage from the part of the push that could not be travelled
  bool fell;     // pushed into a chasm
  int wound;     // health actually lost, after defences
  Hex finalHex;  // where the target ends up

  /// Damage before defences: raw plus slam, or raw plus the chasm
  int gross() const { return raw + slam; }
  bool operator==(const DamageOutcome &) const = default;
};

/// Resolves a hit without applying it. `direction` is one of kDirections;
/// `extraPush` is added to the push only (Momentum, abilities whose push differs
/// from their damage) and may be negative.
DamageOutcome resolve(const Board &board, const HeroState &target,
                      const HeroState &other, int raw, Hex direction,
                      const RulesConfig &rules, int extraPush = 0);

/// What a slice would do if the hero stepped onto `landing`, which must be
/// adjacent to the enemy. Computed without touching anything.
DamageOutcome previewSlice(const RoundState &round, const HeroState &hero,
                           Hex landing);

/// Resolves a hit and applies it, appending what happened. A knockout ends the
/// round.
DamageOutcome apply(RoundState &round, HeroState &target, int raw, Hex direction,
                    std::vector<Event> &events, int extraPush = 0);

/// Damage with no source and no push: a hero standing on a ring as it falls
/// into the sea (§8). Still goes through the defences.
void drop(RoundState &round, HeroState &target, std::vector<Event> &events);

} // namespace Game::Rules::Combat
