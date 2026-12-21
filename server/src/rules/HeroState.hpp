#pragma once

#include "rules/Heroes.hpp"
#include "rules/Hex.hpp"
#include "rules/RulesConfig.hpp"
#include "rules/Upgrades.hpp"

#include <limits>
#include <optional>
#include <vector>

namespace Game::Rules {

/// A flat damage reduction with its own floor (§13.3, step 5)
struct Reduction {
  int amount;
  int floor;
  bool operator==(const Reduction &) const = default;
};

/// One hero during a round. Base numbers come from RulesConfig and the hero's
/// definition, everything else is derived from the upgrades held and recomputed
/// whenever they change.
class HeroState {
public:
  HeroState(int index, const HeroDefinition &definition, Hex position,
            const RulesConfig &rules = RulesConfig{});

  /// Seat, 0 or 1
  int index() const { return index_; }
  const HeroDefinition &definition() const { return *definition_; }
  const RulesConfig &rules() const { return rules_; }

  // ---- State the round changes as it is played ----

  Hex position;
  int health = 0;
  /// Move points left this turn
  int mp = 0;
  /// Winged Sandals: Perseus already passed through a boulder this turn
  bool sandalsUsedThisTurn = false;
  int cooldownRemaining = 0;
  /// Own turns taken this round. Cooldowns and parity count in these.
  int ownTurnsTaken = 0;
  /// Where the hero stood at the start of this turn
  std::optional<Hex> turnStartHex;
  /// Where the hero stood at the start of the previous turn (Ariadne's Thread)
  std::optional<Hex> previousTurnStart;
  /// Gorgon's Gaze: zero move points on the next turn
  bool affectedByGorgonsGaze = false;

  const std::vector<UpgradeId> &upgrades() const { return upgrades_; }
  bool isDown() const { return health <= 0; }
  bool abilityReady() const { return cooldownRemaining <= 0; }

  // ---- Derived stats ----

  int maxHealth() const { return maxHealth_; }
  int mpPerTurn() const { return mpPerTurn_; }
  int sliceDamage() const { return sliceDamage_; }
  int abilityDamage() const { return abilityDamage_; }
  int abilityRange() const { return abilityRange_; }
  int abilityPush() const { return abilityPush_; }
  int abilityCooldown() const { return abilityCooldown_; }
  int screeCost() const { return screeCost_; }
  /// Anchor: subtracted from a push before it is resolved (§13.3)
  int pushResistance() const { return pushResistance_; }
  /// Tower Shield and Bulwark cap a push instead of shortening it
  int maxPush() const { return maxPush_; }
  bool immuneToSlam() const { return immuneToSlam_; }
  const std::vector<Reduction> &reductions() const { return reductions_; }

  // ---- Achilles' parity (§11) ----

  /// Heel on his odd turns, Ichor on even ones. Before his first turn of the
  /// round he counts as in Heel: the GDD does not say, and the alternative gives
  /// an Achilles who moves second a free invulnerable turn.
  bool inHeel() const;
  bool inIchor() const;
  /// Step 6 of the damage pipeline: Heel doubles the wound
  int damageMultiplier() const { return inHeel() ? 2 : 1; }
  /// Step 7: Ichor zeroes it. Neither state touches the push (R4).
  bool immune() const { return inIchor(); }

  /// Slice damage including Rage of Peleus' Son, which works only in Heel
  int effectiveSliceDamage() const;

  // ---- Upgrades ----

  void addUpgrade(UpgradeId id);
  int count(UpgradeId id) const;
  bool has(UpgradeId id) const { return count(id) > 0; }

  /// New round: full health, ability ready, turn count and parity cleared (§2.3)
  void resetForRound(Hex start);

private:
  void recomputeDerived();
  bool isAchilles() const;

  int index_;
  const HeroDefinition *definition_; // points into the catalog, never null
  RulesConfig rules_;
  std::vector<UpgradeId> upgrades_;

  int maxHealth_ = 0;
  int mpPerTurn_ = 0;
  int sliceDamage_ = 0;
  int abilityDamage_ = 0;
  int abilityRange_ = 0;
  int abilityPush_ = 0;
  int abilityCooldown_ = 0;
  int screeCost_ = 0;
  int pushResistance_ = 0;
  int maxPush_ = std::numeric_limits<int>::max();
  bool immuneToSlam_ = false;
  std::vector<Reduction> reductions_;
};

} // namespace Game::Rules
