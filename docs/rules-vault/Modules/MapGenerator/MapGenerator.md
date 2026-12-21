---
tags:
  - rules/namespace
cpp: "Game::Rules::MapGenerator"
header: "server/src/rules/MapGenerator.hpp"
source: "server/src/rules/MapGenerator.cpp"
---

# MapGenerator

> `Game::Rules::MapGenerator` · namespace · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

**§5: terrain is generated for one half and rotated onto the other, so the board is symmetric by construction.**

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[MapGenerator.generate\|generate]] | public | A validated, half-turn symmetric board. Retries with `seed + 1, + 2, …`, falls back to [[MapGenerator.fallback]] after `maxAttempts` (§5.6). |
| [[MapGenerator.attempt\|attempt]] | public | One generation pass without validation: boulder, scree and chasm clumps by random walks, one shrine, then mirror. |
| [[MapGenerator.validate\|validate]] | public | The checks of §5.4 plus one of our own. |
| [[MapGenerator.floodFill\|floodFill]] | public | Passable hexes reachable from `from` by walking (empty if `from` is impassable). |
| [[MapGenerator.fallback\|fallback]] | public | The hand-made sparse board of §5.6 that always validates. |

## Internal
| Member | Kind | Summary |
|---|---|---|
| [[MapGenerator.paintClumps\|paintClumps]] | internal (anonymous namespace) | Seeds a hex in the half and staggers away, painting open hexes; bounded to `budget * 40` attempts. |
| [[MapGenerator.placeShrine\|placeShrine]] | internal (anonymous namespace) | Picks an open hex in the shrine band with at least 3 passable neighbours. |
| [[MapGenerator.mirrorFirstHalf\|mirrorFirstHalf]] | internal (anonymous namespace) | Copies seat 0's half onto seat 1's by [[Hex.mirror]]. |
