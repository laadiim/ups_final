---
tags:
  - rules/struct
cpp: "Game::Rules::HeroDefinition"
header: "server/src/rules/Heroes.hpp"
source: "server/src/rules/Heroes.cpp"
---

# HeroDefinition

> `Game::Rules::HeroDefinition` · struct · `server/src/rules/Heroes.hpp` · `server/src/rules/Heroes.cpp`

**Static catalog entry of a hero: ids, texts, passive, ability numbers and signature upgrade.**

All `string_view`s point at string literals, so definitions are `constexpr` and live
for the whole program. Get them from [[HeroCatalog.heroDefinition]]; a
[[HeroState]] keeps a pointer to one.

## Fields
| Field | Type | Meaning |
|---|---|---|
| `id` | `HeroId` | [[HeroId]] |
| `key` | `std::string_view` | `hero_id` in the protocol, e.g. `achilles` |
| `name / epithet / archetype` | `std::string_view` | display texts (English) |
| `passive` | `HeroPassive` | [[HeroPassive]] |
| `passiveName / passiveText` | `std::string_view` | display texts |
| `abilityId` | `std::string_view` | `ability_id` in the protocol; key into [[AbilityRegistry.abilityFor]] |
| `abilityName / abilityText` | `std::string_view` | display texts |
| `abilityCooldown / abilityRange / abilityDamage / abilityPush` | `int` | base ability numbers before upgrades |
| `signature` | `UpgradeId` | the hero's own Greater upgrade (§10.5) |
| `passiveLive / abilityLive` | `bool` | false while that half of the kit is not implemented |

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[HeroDefinition.playable\|playable]] | public | `passiveLive && abilityLive`: offered at hero select only when both halves of the kit work. |
