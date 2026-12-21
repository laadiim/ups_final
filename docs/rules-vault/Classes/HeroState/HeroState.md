---
tags:
  - rules/class
cpp: "Game::Rules::HeroState"
header: "server/src/rules/HeroState.hpp"
source: "server/src/rules/HeroState.cpp"
---

# HeroState

> `Game::Rules::HeroState` · class · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

**One hero during a match: position, health, move points, cooldown, upgrades and the stats derived from them.**

Base numbers come from [[RulesConfig]] and the hero's [[HeroDefinition]]; everything
else is **derived from the upgrades held** and recomputed whenever they change
([[HeroState.recomputeDerived]]). The two heroes live in [[MatchState]] for the whole
match (so upgrades persist); each [[RoundState]] only holds a reference to them and
[[HeroState.resetForRound]] refreshes them between rounds.

The mutable round state is exposed as **public fields** (the rules write them
directly). The app must treat them as read-only: read them through
`match.round()->hero(seat)`, never modify them.

## Fields
| Field | Type | Meaning |
|---|---|---|
| `position` | `Hex` | Where the hero stands. |
| `health` | `int` | Current health; `<= 0` means knocked out. |
| `mp` | `int` | Move points left this turn. |
| `sandalsUsedThisTurn` | `bool` | Winged Sandals: Perseus already passed through a boulder this turn. |
| `cooldownRemaining` | `int` | Own turns until the ability is ready again; 0 = ready. |
| `ownTurnsTaken` | `int` | Own turns taken this round. Cooldowns and Achilles' parity count these. |
| `turnStartHex` | `std::optional<Hex>` | Where the hero stood at the start of this turn. |
| `previousTurnStart` | `std::optional<Hex>` | Where the hero stood at the start of the previous turn (Ariadne's Thread). |
| `affectedByGorgonsGaze` | `bool` | Petrified: the next turn begins with 0 MP. SNAPSHOT `zkamenělý`. |

## Identity and state
| Member | Kind | Summary |
|---|---|---|
| [[HeroState.HeroState\|HeroState]] | constructor | Creates a hero at full health with no upgrades. |
| [[HeroState.index\|index]] | public | Seat of this hero, 0 or 1. |
| [[HeroState.definition\|definition]] | public | The hero's catalog entry (id, key, passive, ability numbers). |
| [[HeroState.rules\|rules]] | public | The tuning the hero was created with. |
| [[HeroState.upgrades\|upgrades]] | public | Upgrades held, in the order taken. A stacking upgrade appears once per copy (as SNAPSHOT expects). |
| [[HeroState.isDown\|isDown]] | public | `health <= 0`. |
| [[HeroState.abilityReady\|abilityReady]] | public | `cooldownRemaining <= 0`. Only the cooldown; see [[Ability.canUse]] for the full check. |

## Derived stats
| Member | Kind | Summary |
|---|---|---|
| [[HeroState.maxHealth\|maxHealth]] | public | `hpBase + 3·Vigor + 6·TitansVigor`. |
| [[HeroState.mpPerTurn\|mpPerTurn]] | public | `mpBase + Fleet + 2·Windrunner (+1 Swift of Foot)`. |
| [[HeroState.sliceDamage\|sliceDamage]] | public | `sliceDamage + Might + Wrath`. |
| [[HeroState.abilityDamage\|abilityDamage]] | public | Ability damage after signatures, `+ Wrath`. |
| [[HeroState.abilityRange\|abilityRange]] | public | Ability range after signatures, `+1` with Hunter's Eye. |
| [[HeroState.abilityPush\|abilityPush]] | public | Ability push after signatures. |
| [[HeroState.abilityCooldown\|abilityCooldown]] | public | Full cooldown: `max(2, definition. |
| [[HeroState.screeCost\|screeCost]] | public | 1 with Sure-footed or Winged Sandals, otherwise `RulesConfig::screeCost`. |
| [[HeroState.pushResistance\|pushResistance]] | public | Anchor count: subtracted from every push before it is resolved (§13. |
| [[HeroState.maxPush\|maxPush]] | public | 1 with Tower Shield (Ajax) or Bulwark, otherwise `INT_MAX`. |
| [[HeroState.immuneToSlam\|immuneToSlam]] | public | Tower Shield, Bulwark or Ironhide: slam damage is zeroed. |
| [[HeroState.reductions\|reductions]] | public | Flat damage reductions ([[Reduction]]): one `{1, floor 1}` per Aegis, plus one for Nemean Hide. |

## Achilles' parity (§11)
| Member | Kind | Summary |
|---|---|---|
| [[HeroState.inHeel\|inHeel]] | public | Achilles in Heel: on his odd own turns (and before his first turn) damage he takes is doubled. |
| [[HeroState.inIchor\|inIchor]] | public | Achilles in Ichor: on his even own turns all damage he takes is zero. |
| [[HeroState.damageMultiplier\|damageMultiplier]] | public | Step 6 of the damage pipeline: 2 in Heel, otherwise 1. |
| [[HeroState.immune\|immune]] | public | Step 7 of the damage pipeline: true in Ichor (wound becomes 0). Pushes are unaffected (R4). |
| [[HeroState.effectiveSliceDamage\|effectiveSliceDamage]] | public | The slice's raw damage: `sliceDamage()` plus 1 with Rage of Peleus' Son while in Heel. |

## Upgrades and lifecycle
| Member | Kind | Summary |
|---|---|---|
| [[HeroState.addUpgrade\|addUpgrade]] | public | Adds an upgrade and recomputes the derived stats. |
| [[HeroState.count\|count]] | public | How many copies of an upgrade the hero holds. |
| [[HeroState.has\|has]] | public | `count(id) > 0`. |
| [[HeroState.resetForRound\|resetForRound]] | public | New round: back to `start`, full health, 0 MP, ability ready, turn count and parity cleared, gaze and sandals cleared (§2.3). |

## Private
| Member | Kind | Summary |
|---|---|---|
| [[HeroState.recomputeDerived\|recomputeDerived]] | private | Rebuilds every derived stat from rules, definition and upgrades; clamps health. |
| [[HeroState.isAchilles\|isAchilles]] | private | The hero's passive is `IchorAndHeel`. |
