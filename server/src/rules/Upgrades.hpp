#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace Game::Rules {

enum class UpgradePool : std::uint8_t { Common, Greater, Signature };

enum class UpgradeId : std::uint8_t {
  // §10.4 Common
  Vigor,
  Might,
  Fleet,
  Focus,
  Aegis,
  SureFooted,
  Ironhide,
  Anchor,
  Momentum,
  HuntersEye,
  // §10.5 Greater
  TitansVigor,
  Wrath,
  Windrunner,
  SecondWind,
  Bulwark,
  Echo,
  // §11 Signatures, one per hero
  RageOfPeleusSon,
  TheTwelveLabours,
  TheAvertedEye,
  TheGreatBow,
  TheCalydonianHunt,
  TheSevenfoldShield,
  LabyrinthLore,
  TheDescent,
};

struct UpgradeDefinition {
  UpgradeId id = UpgradeId::Vigor;
  std::string_view key;  // upgrade_id in the protocol (§2)
  std::string_view name;
  std::string_view text;
  UpgradePool pool = UpgradePool::Common;
  bool stacks = false;   // may be taken any number of times (§10.1)
  bool live = false;     // false while the effect is not implemented yet
};

/// The upgrade pools of §10.4 and §10.5 and the eight signatures of §11, in the
/// order of UpgradeId
const std::array<UpgradeDefinition, 24> &upgradeCatalog();

const UpgradeDefinition &upgradeDefinition(UpgradeId id);

/// Every upgrade of a pool, in catalog order
std::vector<UpgradeId> upgradePool(UpgradePool pool);

/// What can still be offered to a player holding `held`: an upgrade that stacks
/// any number of times, any other one only until it is taken (§10.1). Upgrades
/// whose effect is not implemented yet are never offered.
std::vector<UpgradeId> availableTo(UpgradePool pool,
                                   const std::vector<UpgradeId> &held);

/// Looks an upgrade up by its protocol key, e.g. "sure_footed"
std::optional<UpgradeId> findUpgrade(std::string_view key);

} // namespace Game::Rules
