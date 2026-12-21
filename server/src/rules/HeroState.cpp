#include "HeroState.hpp"

#include <algorithm>

namespace Game::Rules {

HeroState::HeroState(int index, const HeroDefinition &definition, Hex position,
                     const RulesConfig &rules)
    : position(position), index_(index), definition_(&definition), rules_(rules) {
  recomputeDerived();
  health = maxHealth_;
}

bool HeroState::isAchilles() const {
  return definition_->passive == HeroPassive::IchorAndHeel;
}

bool HeroState::inHeel() const {
  return isAchilles() && std::max(ownTurnsTaken, 1) % 2 == 1;
}

bool HeroState::inIchor() const { return isAchilles() && !inHeel(); }

int HeroState::effectiveSliceDamage() const {
  return sliceDamage_ + (has(UpgradeId::RageOfPeleusSon) && inHeel() ? 1 : 0);
}

int HeroState::count(UpgradeId id) const {
  return static_cast<int>(std::count(upgrades_.begin(), upgrades_.end(), id));
}

void HeroState::addUpgrade(UpgradeId id) {
  upgrades_.push_back(id);
  const int before = maxHealth_;
  recomputeDerived();

  // Vigor and Titan's Vigor heal by exactly what they added
  if (id == UpgradeId::Vigor || id == UpgradeId::TitansVigor)
    health = std::min(maxHealth_, health + (maxHealth_ - before));
}

void HeroState::recomputeDerived() {
  const HeroDefinition &def = *definition_;

  maxHealth_ = rules_.hpBase + 3 * count(UpgradeId::Vigor) +
               6 * count(UpgradeId::TitansVigor);

  mpPerTurn_ = rules_.mpBase + count(UpgradeId::Fleet) +
               2 * count(UpgradeId::Windrunner) +
               (def.passive == HeroPassive::SwiftOfFoot ? 1 : 0);

  sliceDamage_ =
      rules_.sliceDamage + count(UpgradeId::Might) + count(UpgradeId::Wrath);

  // Signatures override the ability's numbers before the general modifiers
  if (has(UpgradeId::TheGreatBow)) {
    abilityDamage_ = 3;
    abilityPush_ = 3;
    abilityRange_ = 6;
  } else if (has(UpgradeId::TheAvertedEye)) {
    abilityDamage_ = 1;
    abilityPush_ = 0;
    abilityRange_ = 4;
  } else if (has(UpgradeId::TheTwelveLabours)) {
    abilityDamage_ = 2;
    abilityPush_ = 5;
    abilityRange_ = def.abilityRange;
  } else {
    abilityDamage_ = def.abilityDamage;
    abilityPush_ = def.abilityPush;
    abilityRange_ = def.abilityRange;
  }

  abilityDamage_ += count(UpgradeId::Wrath);
  abilityRange_ += has(UpgradeId::HuntersEye) ? 1 : 0;
  abilityCooldown_ = std::max(2, def.abilityCooldown - count(UpgradeId::Focus));

  screeCost_ = has(UpgradeId::SureFooted) || def.passive == HeroPassive::WingedSandals
                   ? 1
                   : rules_.screeCost;

  pushResistance_ = count(UpgradeId::Anchor);

  const bool cappedPush =
      has(UpgradeId::Bulwark) || def.passive == HeroPassive::TowerShield;
  maxPush_ = cappedPush ? 1 : std::numeric_limits<int>::max();
  immuneToSlam_ = cappedPush || has(UpgradeId::Ironhide);

  reductions_.clear();
  for (int i = 0; i < count(UpgradeId::Aegis); ++i)
    reductions_.push_back({1, 1});
  if (def.passive == HeroPassive::NemeanHide)
    reductions_.push_back({1, 1});

  health = std::min(health, maxHealth_);
}

void HeroState::resetForRound(Hex start) {
  position = start;
  recomputeDerived();
  health = maxHealth_;
  mp = 0;
  cooldownRemaining = 0;
  ownTurnsTaken = 0;
  turnStartHex.reset();
  previousTurnStart.reset();
  affectedByGorgonsGaze = false;
  sandalsUsedThisTurn = false;
}

} // namespace Game::Rules
