---
tags:
  - rules/struct
cpp: "Game::Rules::RulesConfig"
header: "server/src/rules/RulesConfig.hpp"
---

# RulesConfig

> `Game::Rules::RulesConfig` · struct · `server/src/rules/RulesConfig.hpp`

**Every number the rules use, in one place (GDD §3, §5.2). `RulesConfig{}` is the default tuning.**

Plain aggregate, copied freely: [[Board]], [[HeroState]], [[MatchState]] and
[[Match]] each keep a copy. Pass a custom one to [[Match.Match]] to change the
tuning (e.g. a smaller board in tests). There is no validation of the values; keep
them sane (positive budgets, `chasmMin <= chasmMax`, `collapseEvery > 0`, …).

## Fields
| Field | Type | Meaning |
|---|---|---|
| `boardRadius` | `int = 4` | Board radius. 4 → 61 hexes. |
| `hpBase` | `int = 10` | Starting maximum health. |
| `mpBase` | `int = 3` | Move points per turn. |
| `sliceDamage` | `int = 1` | Damage of one slice. |
| `sliceCap` | `int = 2` | Slices that may deal damage in one turn (R3). |
| `slamDamage` | `int = 1` | Damage per hex of push that cannot be travelled (R5). |
| `slamCap` | `int = 2` | Max slam hexes counted from one hit (R5). |
| `chasmDamage` | `int = 3` | Damage for falling into a chasm (R8). |
| `screeCost` | `int = 2` | Move points to enter scree. |
| `collapseStart` | `int = 18` | Global turn on which the shore begins to fall (§8). |
| `collapseEvery` | `int = 2` | Turns between collapses. |
| `roundWins` | `int = 3` | Round victories needed to win the match. |
| `secondsStep` | `int = 1` | Extra MP on global turn 2 (§7.4). |
| `koWinPicks / koWinOffers` | `int = 1 / 3` | Round winner takes 1 of 3 Common upgrades. |
| `koLossPicks / koLossOffers` | `int = 2 / 4` | Round loser takes 2 of 4 (2 Common + 2 Greater). |
| `shrinePicks / shrineOffers` | `int = 1 / 2` | Shrine: take 1 of 2 Common. |
| `boulderBudget` | `int = 6` | Boulders placed per half. |
| `screeBudget` | `int = 6` | Scree placed per half. |
| `chasmMin / chasmMax` | `int = 1 / 2` | Chasms per half, inclusive range. |
| `boulderWalk / screeWalk / chasmWalk` | `int = 3 / 4 / 2` | Random walk length per clump. |
| `shrineBandMin / shrineBandMax` | `int = 2 / 3` | Distance from centre where a shrine may be placed. |
| `chasmStartClearance` | `int = 2` | No chasm within this distance of a start hex. |
| `maxAttempts` | `int = 50` | Generation attempts before the fallback board. |
| `maxImpassablePercent` | `int = 40` | Reject boards with more impassable hexes than this percentage. |

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[RulesConfig.collapseCount\|collapseCount]] | public | How many rings fall: `boardRadius - 1` (the innermost ring never falls). 3 by default. |
| [[RulesConfig.roundDeadlineTurn\|roundDeadlineTurn]] | public | Global turn on which the round ends if both heroes stand: `collapseStart + collapseEvery * collapseCount()` (24 by default). |
| [[RulesConfig.startA\|startA]] | public | Seat 0's start hex: `{-R, R}`, a corner in seat 0's half. |
| [[RulesConfig.startB\|startB]] | public | Seat 1's start hex: `{R, -R}`, the mirror of `startA`. |
