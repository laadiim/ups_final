#pragma once

#include "rules/Hex.hpp"

namespace Game::Rules {

/// Every number the rules use, in one place (GDD §3), including the map
/// generator's parameters (§5.2). The defaults are the values printed in the GDD,
/// so RulesConfig{} is the default tuning.
struct RulesConfig {
  // ---- §3 Core constants ----

  /// Board radius in hexes. A radius-4 hexagon is 61 hexes.
  int boardRadius = 4;

  /// Starting maximum health
  int hpBase = 10;

  /// Move points per turn
  int mpBase = 3;

  /// Damage dealt by one slice
  int sliceDamage = 1;

  /// Slices that may deal damage in one turn (R3)
  int sliceCap = 2;

  /// Damage per hex of push that cannot be travelled (R5)
  int slamDamage = 1;

  /// Maximum slam damage from a single hit (R5)
  int slamCap = 2;

  /// Damage for being pushed into a chasm (R8)
  int chasmDamage = 3;

  /// Move points to enter a scree hex
  int screeCost = 2;

  /// Turn on which the shore begins to fall (§8)
  int collapseStart = 18;

  /// Turns between collapses
  int collapseEvery = 2;

  /// Round victories needed to win the match: best of three (the GDD has 3)
  int roundWins = 2;

  /// Extra move point for whoever takes the second turn of a round (§7.4)
  int secondsStep = 1;

  // Upgrade draws: how many upgrades are taken and how many offered (§10.1)
  int koWinPicks = 1;
  int koWinOffers = 3;
  int koLossPicks = 2;
  int koLossOffers = 4;
  int shrinePicks = 1;
  int shrineOffers = 2;

  // ---- §5.2 Map generation ----

  /// Boulder hexes placed per half
  int boulderBudget = 6;

  /// Scree hexes placed per half
  int screeBudget = 6;

  /// Chasm hexes placed per half, an inclusive range
  int chasmMin = 1;
  int chasmMax = 2;

  /// Steps of each random walk that seeds a clump
  int boulderWalk = 3;
  int screeWalk = 4;
  int chasmWalk = 2;

  /// Distance from the centre at which a shrine may be placed
  int shrineBandMin = 2;
  int shrineBandMax = 3;

  /// No chasm may be generated within this distance of a start hex
  int chasmStartClearance = 2;

  /// Generation attempts before falling back to a stock board
  int maxAttempts = 50;

  /// A generated board is rejected if more than this percentage of it is
  /// impassable. Integer percent instead of the C# double 0.40, so the check
  /// `impassable * 100 > count * maxImpassablePercent` is exact.
  int maxImpassablePercent = 40;

  // ---- Derived ----

  /// How many rings fall. The innermost ring never falls (§8), so on a radius-4
  /// board that is rings 4, 3 and 2.
  constexpr int collapseCount() const { return boardRadius - 1; }

  /// Turn on which the round ends if both heroes are still standing (§8). With
  /// the defaults the rings fall on turns 18, 20 and 22, and 24 is the deadline.
  constexpr int roundDeadlineTurn() const {
    return collapseStart + collapseEvery * collapseCount();
  }

  /// Player A's start: a corner of the hexagon, in A's own half
  constexpr Hex startA() const { return {-boardRadius, boardRadius}; }

  /// Player B's start: the opposite corner, mirror of A's (§4.3)
  constexpr Hex startB() const { return {boardRadius, -boardRadius}; }
};

} // namespace Game::Rules
