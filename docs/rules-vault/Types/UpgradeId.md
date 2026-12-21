---
tags:
  - rules/enum
---

# UpgradeId

```cpp
enum class UpgradeId : std::uint8_t { Vigor, Might, …, TheDescent };  // 24 values
```
> `Game::Rules::UpgradeId` · `server/src/rules/Upgrades.hpp`

Catalog order; also the index into [[UpgradeCatalog.upgradeCatalog]]. Convert from the
network with [[UpgradeCatalog.findUpgrade]].

| Id | Key | Pool | Stacks | Live | Effect (where) |
|---|---|---|---|---|---|
| Vigor | `vigor` | Common | yes | yes | +3 max HP, heal 3 ([[HeroState.maxHealth]], [[HeroState.addUpgrade]]) |
| Might | `might` | Common | yes | yes | +1 slice damage (and so +1 push) |
| Fleet | `fleet` | Common | yes | yes | +1 MP/turn |
| Focus | `focus` | Common | yes | yes | -1 cooldown, min 2 |
| Aegis | `aegis` | Common | yes | yes | -1 damage taken, min 1 ([[Reduction]]) |
| SureFooted | `sure_footed` | Common | no | yes | scree costs 1 |
| Ironhide | `ironhide` | Common | no | yes | no slam damage |
| Anchor | `anchor` | Common | yes | yes | pushed 1 fewer ([[HeroState.pushResistance]]) |
| Momentum | `momentum` | Common | no | yes | first slice each turn pushes +1 ([[RoundState.step]]) |
| HuntersEye | `hunters_eye` | Common | no | yes | +1 ability range |
| TitansVigor | `titans_vigor` | Greater | no | yes | +6 max HP, heal 6 |
| Wrath | `wrath` | Greater | no | yes | +1 slice and ability damage |
| Windrunner | `windrunner` | Greater | no | yes | +2 MP/turn |
| SecondWind | `second_wind` | Greater | no | **no** | — |
| Bulwark | `bulwark` | Greater | no | yes | max push 1, no slam |
| Echo | `echo` | Greater | no | **no** | — |
| RageOfPeleusSon | `rage_of_peleus_son` | Signature | no | yes | Achilles: +1 slice damage in Heel |
| TheTwelveLabours | `the_twelve_labours` | Signature | no | yes | Heracles: throw deals 2, reaches 5 |
| TheAvertedEye | `the_averted_eye` | Signature | no | yes | Perseus: gaze range 4, deals 1, no push |
| TheGreatBow | `the_great_bow` | Signature | no | yes | Odysseus: shot deals 3, pushes 3, range 6 |
| TheCalydonianHunt | `the_calydonian_hunt` | Signature | no | no | Atalanta (not playable) |
| TheSevenfoldShield | `the_sevenfold_shield` | Signature | no | no | Ajax (not playable) |
| LabyrinthLore | `labyrinth_lore` | Signature | no | no | Theseus (not playable) |
| TheDescent | `the_descent` | Signature | no | no | Orpheus (not playable) |

Upgrades that are not live are never offered ([[UpgradeCatalog.availableTo]]).
