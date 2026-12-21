---
tags:
  - rules/class
cpp: "Game::Rules::Board"
header: "server/src/rules/Board.hpp"
source: "server/src/rules/Board.cpp"
---

# Board

> `Game::Rules::Board` · class · `server/src/rules/Board.hpp` · `server/src/rules/Board.cpp`

**The hexfield: a radius-R hexagon (61 hexes for R = 4) with the Omphalos at the origin, plus the collapsing shore.**

Terrain is stored in a plain vector in the canonical order of [[HexMath.range]] (q,
then r), which is exactly the order of the protocol terrain string. Lookup is O(1)
through a per-column start index.

The board also owns the collapsing shore (GDD §8): [[Board.survivingRadius]] is the
outermost ring still standing. Fallen rings stay on the board as `Chasm`, so the
geometry never changes, only what is walkable.

**Copy semantics:** copying a `Board` makes an independent copy (C# `Board.Clone`).
A [[RoundState]] owns its board by value.

**Where boards come from:** [[MapGenerator.generate]] (each round),
[[MapGenerator.fallback]], or the constructor plus [[Board.set]] in tests.

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[Board.Board\|Board]] | constructor | Open board of radius `rules.boardRadius` with the Omphalos in the middle. |

## Geometry
| Member | Kind | Summary |
|---|---|---|
| [[Board.rules\|rules]] | public | The [[RulesConfig]] the board was built with. |
| [[Board.radius\|radius]] | public | Full radius. Hexes outside it do not exist. |
| [[Board.survivingRadius\|survivingRadius]] | public | The outermost ring that has not fallen into the sea yet. |
| [[Board.hexes\|hexes]] | public | Every hex of the board, in the order of the protocol terrain string (q ascending, then r). |
| [[Board.count\|count]] | public | Number of hexes (`hexes().size()`), 61 for radius 4. |
| [[Board.contains\|contains]] | public | True if `h` is on the board. Safe for **any** coordinates, including huge ones from the network. |

## Terrain
| Member | Kind | Summary |
|---|---|---|
| [[Board.at\|at]] | public | Terrain of a hex on the board. |
| [[Board.set\|set]] | public | Changes the terrain of a hex (map generation, tests, collapse). |
| [[Board.terrainAt\|terrainAt]] | public | Terrain of any hex; off the board counts as `Chasm`. |
| [[Board.isPassable\|isPassable]] | public | A hero may stand here. False off the board. |
| [[Board.stopsPush\|stopsPush]] | public | A push travelling into this hex stops (R6): boulders, the Omphalos, and the edge of the board. |
| [[Board.blocksSight\|blocksSight]] | public | Blocks line of sight (R11). False off the board. |
| [[Board.moveCost\|moveCost]] | public | Move points to step onto the hex for a hero with no modifiers; [[kImpassableCost]] if impassable. |
| [[Board.shrineHexes\|shrineHexes]] | public | All hexes whose terrain is `Shrine`, in board order. |
| [[Board.blockingNeighbours\|blockingNeighbours]] | public | How many of the six neighbours stop a push — the GDD's "exits" count (§9.4). |

## Collapse
| Member | Kind | Summary |
|---|---|---|
| [[Board.nextRingToFall\|nextRingToFall]] | public | The ring due to fall next, so the client can show it a full turn in advance (§14). |
| [[Board.collapseOutermostRing\|collapseOutermostRing]] | public | The outermost surviving ring falls into the sea and becomes chasm (§8). |
| [[Board.nearestFreeHex\|nearestFreeHex]] | public | Where a hero who fell into a chasm lands (R8): the nearest passable hex not in `occupied`. |

## Private
| Member | Kind | Summary |
|---|---|---|
| [[Board.index\|index]] | private | Position of the hex in the internal vectors, empty if off the board. Basis of [[Board.contains]]. |

## Private data
| Member | Meaning |
|---|---|
| `rules_` | copy of the [[RulesConfig]] |
| `survivingRadius_` | see [[Board.survivingRadius]] |
| `hexes_` | `range(radius)`, sorted by q then r |
| `cells_` | `cells_[i]` is the terrain of `hexes_[i]` |
| `columnStart_` | index of the first hex of each column q |
