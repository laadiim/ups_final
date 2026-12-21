#pragma once

#include "rules/Board.hpp"
#include "rules/HeroState.hpp"
#include "rules/Hex.hpp"

#include <map>
#include <optional>
#include <vector>

namespace Game::Rules {
class RoundState;
}

/// R12 legal movement, Perseus' Winged Sandals and the slice enumeration of §13.4
namespace Game::Rules::Movement {

/// Move points to step onto a hex, with Sure-footed and Winged Sandals.
/// kImpassableCost if the hex cannot be entered.
int stepCost(const Board &board, const HeroState &hero, Hex target);

/// R12. One step into an adjacent hex, never onto the enemy or impassable
/// terrain, paid out of the move points
bool canStep(const RoundState &round, const HeroState &hero, Hex target);

/// Every hex the hero may step to right now
std::vector<Hex> legalSteps(const RoundState &round, const HeroState &hero);

/// §13.4. Steps that are slices: from a hex adjacent to the enemy to another one,
/// while the slice cap is not spent. At most two at any moment.
std::vector<Hex> legalSlices(const RoundState &round, const HeroState &hero);

// ---- Winged Sandals ----

/// Perseus has the sandals and has not passed through a boulder this turn
bool hasPhase(const HeroState &hero);

/// The hex a pass from `from` to `to` goes through: the one between them on a
/// straight line two hexes long, empty if they are not placed like that
std::optional<Hex> phaseThrough(Hex from, Hex to);

/// The boulder costs 1, like open ground would, plus the landing hex
int phaseCost(const Board &board, const HeroState &hero, Hex target);

/// Once per turn, straight through one boulder (or the Omphalos, which behaves
/// like one) onto the legal hex beyond it
bool canPhase(const RoundState &round, const HeroState &hero, Hex target);

/// Every hex the hero may pass to right now
std::vector<Hex> legalPhases(const RoundState &round, const HeroState &hero);

/// Every hex reachable with the move points in hand and what it costs to get
/// there. For highlighting only, movement is always one step at a time.
std::map<Hex, int> reachable(const RoundState &round, const HeroState &hero);

} // namespace Game::Rules::Movement
