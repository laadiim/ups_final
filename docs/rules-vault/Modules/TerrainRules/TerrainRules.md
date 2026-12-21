---
tags:
  - rules/module
cpp: "Game::Rules"
header: "server/src/rules/Terrain.hpp"
---

# TerrainRules

> `Game::Rules` · module · `server/src/rules/Terrain.hpp`

**constexpr predicates on a single Terrain value, plus kImpassableCost.**

These look at the terrain only. The [[Board]] has same-named members that take a
[[Hex]] and also handle off-board hexes; prefer those when you have a position.

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[TerrainRules.isPassable\|isPassable]] | public | A hero may walk onto it: Open, Scree, Shrine. |
| [[TerrainRules.blocksPush\|blocksPush]] | public | Stops a push; the rest of the push turns into slam damage (R6). Boulder and Omphalos. |
| [[TerrainRules.blocksSight\|blocksSight]] | public | Blocks line of sight (R11). Boulder and Omphalos; chasm, scree and shrine do not. |
| [[TerrainRules.moveCost\|moveCost]] | public | Move points to step onto this terrain, [[kImpassableCost]] if a hero cannot. |
