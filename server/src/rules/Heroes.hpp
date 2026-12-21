#pragma once

#include "rules/Upgrades.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace Game::Rules {

enum class HeroId : std::uint8_t {
  Achilles,
  Heracles,
  Perseus,
  Odysseus,
  Atalanta,
  Ajax,
  Theseus,
  Orpheus,
};

/// Each hero has one passive that is always on (GDD §11). Pure stat modifiers
/// are read by HeroState, the others need code in the rules.
enum class HeroPassive : std::uint8_t {
  None,           // no passive (test dummies)
  IchorAndHeel,   // Achilles: parity flips each own turn, Heel doubles damage taken, Ichor zeroes it
  NemeanHide,     // Heracles: -1 to all damage taken, minimum 1 per hit
  WingedSandals,  // Perseus: scree costs 1, once per turn he may pass through a boulder
  Metis,          // Odysseus: +1 MP for a turn begun not adjacent to the enemy
  SwiftOfFoot,    // Atalanta: +1 MP per turn
  TowerShield,    // Ajax: never pushed more than one hex, no slam damage
  MinotaurSlayer, // Theseus: once per turn +1 slice damage against an enemy beside hard terrain
  LyresEcho,      // Orpheus: an enemy ending its turn adjacent has -1 MP next turn
};

struct HeroDefinition {
  HeroId id = HeroId::Achilles;
  std::string_view key; // hero_id in the protocol (§2)
  std::string_view name;
  std::string_view epithet;
  std::string_view archetype;

  HeroPassive passive = HeroPassive::None;
  std::string_view passiveName;
  std::string_view passiveText;

  std::string_view abilityId; // key of the ability, see abilities/Ability.hpp
  std::string_view abilityName;
  std::string_view abilityText;
  int abilityCooldown = 0;
  int abilityRange = 0;
  int abilityDamage = 0;
  int abilityPush = 0;

  /// The hero's own Greater upgrade, offered only to them (§10.5)
  UpgradeId signature = UpgradeId::Wrath;

  bool passiveLive = false; // false while the passive is not implemented
  bool abilityLive = false; // false while the ability is not implemented

  /// Offered at hero select only once both halves of the kit work
  constexpr bool playable() const { return passiveLive && abilityLive; }
};

/// The eight launch heroes (§11), in roster order (the order of HeroId)
const std::array<HeroDefinition, 8> &heroCatalog();

const HeroDefinition &heroDefinition(HeroId id);

/// Heroes a player may pick today, in roster order
std::vector<HeroId> playableHeroes();

/// Looks a hero up by its protocol key, e.g. "achilles"
std::optional<HeroId> findHero(std::string_view key);

} // namespace Game::Rules
