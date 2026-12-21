---
tags:
  - rules/namespace
cpp: "Game::Rules::Movement"
header: "server/src/rules/Movement.hpp"
source: "server/src/rules/Movement.cpp"
---

# Movement

> `Game::Rules::Movement` · namespace · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

**R12 legal movement, Perseus' Winged Sandals and the slice enumeration of §13.4.**

Pure queries over a [[RoundState]]; nothing here changes state. [[Match.options]] builds OPTIONS from these.

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[Movement.stepCost\|stepCost]] | public | MP to step onto `target` for this hero (Sure-footed / Winged Sandals make scree 1). |
| [[Movement.canStep\|canStep]] | public | R12: one step into an adjacent, on-board, passable hex not occupied by the enemy, affordable with the MP left. |
| [[Movement.legalSteps\|legalSteps]] | public | Every hex the hero may step to now. OPTIONS `STEPS`. |
| [[Movement.legalSlices\|legalSlices]] | public | §13.4: steps that would be slices — from a hex adjacent to the enemy to another one adjacent to them, while the slice cap is not spent. At most two. |

## Winged Sandals
| Member | Kind | Summary |
|---|---|---|
| [[Movement.hasPhase\|hasPhase]] | public | Perseus with sandals not yet used this turn. |
| [[Movement.phaseThrough\|phaseThrough]] | public | The hex between `from` and `to` if they are exactly two apart in a straight line. |
| [[Movement.phaseCost\|phaseCost]] | public | 1 for the boulder + the landing hex's [[Movement.stepCost]]; [[kImpassableCost]] if the landing is impassable. |
| [[Movement.canPhase\|canPhase]] | public | Once per turn, straight through one boulder or the Omphalos onto a passable, enemy-free hex beyond, affordable with MP. |
| [[Movement.legalPhases\|legalPhases]] | public | All legal phase landings. OPTIONS `PHASES`. |

## Highlighting
| Member | Kind | Summary |
|---|---|---|
| [[Movement.reachable\|reachable]] | public | Every hex reachable with the MP in hand and the cheapest cost to get there (Dijkstra over (hex, sandals spent)). |

## Internal
| Member | Kind | Summary |
|---|---|---|
| [[Movement.canPhaseVia\|canPhaseVia]] | internal (anonymous namespace) | `through` is a boulder/Omphalos, `target` passable and not the enemy. |
