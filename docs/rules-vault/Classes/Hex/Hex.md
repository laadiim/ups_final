---
tags:
  - rules/struct
cpp: "Game::Rules::Hex"
header: "server/src/rules/Hex.hpp"
source: "server/src/rules/Hex.cpp"
---

# Hex

> `Game::Rules::Hex` · struct · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

**A hex in axial coordinates (q, r). The third cube coordinate s = -q - r is implied.**

Value type, trivially copyable, ordered (`<=>` compares q, then r) and hashable, so it
can be a key in `std::map`, `std::set`, `std::unordered_map` and `std::unordered_set`.
The centre of the board is `{0, 0}` (the Omphalos). See [[Coordinates]] for the
whole coordinate system and [[HexMath]] for the free functions (distance, lines, rings).

A `Hex` itself has **no bounds**: any pair of ints is a valid `Hex` value. Whether it
lies on the board is [[Board.contains]]. Always check that first for a hex parsed
from the network.

## Fields
| Field | Type | Meaning |
|---|---|---|
| `q` | `int` | Column. Default 0. |
| `r` | `int` | Row. Default 0. |

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[Hex.s\|s]] | public | The implied third cube coordinate, `-q - r`. |
| [[Hex.arithmetic\|arithmetic]] | public | Component-wise `+`, `-`, and scaling by an int. |
| [[Hex.comparison\|comparison]] | public | Defaulted three-way comparison: `==`, `!=`, `<`, … compare q, then r. |
| [[Hex.length\|length]] | public | Distance from the centre: `(|q| + |q+r| + |r|) / 2`. |
| [[Hex.neighbour\|neighbour]] | public | The adjacent hex in direction `direction` (0–5, index into [[kDirections]]). |
| [[Hex.neighbours\|neighbours]] | public | All six neighbours, in the order of [[kDirections]]. |
| [[Hex.isFirstPlayerHalf\|isFirstPlayerHalf]] | public | True for the half of the board that belongs to seat 0: `r > 0 || (r == 0 && q > 0)`. |
| [[Hex.mirror\|mirror]] | public | Point reflection through the centre: `{-q, -r}`. The board is half-turn symmetric. |
| [[Hex.toString\|toString]] | public | Formats the hex as the protocol does: `q,r`, e.g. `-4,4`. |
| [[Hex.hash\|hash]] | specialisation | Packs q and r into one 64-bit number so `Hex` can key `std::unordered_*` containers without collisions. |
