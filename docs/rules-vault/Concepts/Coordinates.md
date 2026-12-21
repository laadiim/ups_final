---
tags:
  - rules/concept
---

# Coordinates

Axial hex coordinates `(q, r)`, cube `s = -q - r`, centre `(0,0)` = Omphalos. A hex is on
a radius-R board iff `max(|q|, |r|, |s|) <= R` ([[Board.contains]]).

```
directions (kDirections):  0 E (+1,0)   1 NE (+1,-1)  2 NW (0,-1)
                           3 W (-1,0)   4 SW (-1,+1)  5 SE (0,+1)
```

- seat 0 starts at `(-R, R)` ([[RulesConfig.startA]]), seat 1 at `(R, -R)`.
- seat 0's half: `r > 0 || (r == 0 && q > 0)` ([[Hex.isFirstPlayerHalf]]); the other half
  is its [[Hex.mirror]].
- ring k = hexes at distance k ([[HexMath.ring]]); rings R, R-1, …, 2 collapse.
- protocol order of hexes (terrain string): q ascending, then r ascending
  ([[HexMath.range]], [[Board.hexes]]).
- text form `q,r` ([[Hex.toString]]).

The Godot client draws pointy-top hexes (`client/src/Ui/HexLayout.cs`, size 40 px):
`x = size * sqrt(3) * (q + r/2)`, `y = size * 3/2 * r`. See [[Client UI]].
