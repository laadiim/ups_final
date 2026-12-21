---
tags:
  - rules/module
cpp: "Game::Rules"
header: "server/src/rules/Hex.hpp"
source: "server/src/rules/Hex.cpp"
---

# HexMath

> `Game::Rules` · module · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

**Free functions declared in Hex.hpp: distance, adjacency, straight lines, pushes, rings.**

All integer math. The C# original used doubles with epsilon nudges in `Hex.Line`; the
port uses exact fractions and a symbolic nudge (see [[HexMath.line]]), so results are
exact and reproducible on every platform.

Also declared in Hex.hpp: [[kDirections]] and the [[Nudge]] enum.

## Functions
| Member | Kind | Summary |
|---|---|---|
| [[HexMath.distance\|distance]] | public | Hex distance (number of steps) between two hexes. |
| [[HexMath.adjacent\|adjacent]] | public | True when the hexes are neighbours (`distance == 1`). |
| [[HexMath.unitStep\|unitStep]] | public | The direction (one of [[kDirections]]) from a hex to an adjacent hex: `to - from`. |
| [[HexMath.line\|line]] | public | The hexes on the straight segment between the centres of `a` and `b`, both ends included. |
| [[HexMath.pushDirection\|pushDirection]] | public | Direction of a push delivered along the line from `source` to `target`: the last step of that line (GDD §6, R4). |
| [[HexMath.ring\|ring]] | public | The `6 * radius` hexes at exactly `radius` from the centre. |
| [[HexMath.range\|range]] | public | Every hex with `max(|q|, |r|, |s|) <= radius`, ordered by q, then r. |
