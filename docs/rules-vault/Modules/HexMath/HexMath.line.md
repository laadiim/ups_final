---
tags:
  - rules/function
  - rules/HexMath
owner: "[[HexMath]]"
kind: "public function"
header: "server/src/rules/Hex.hpp"
---

# `Game::Rules::line`

> Part of [[HexMath]] · public function · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
std::vector<Hex> line(Hex a, Hex b, Nudge nudge = Nudge::Plus);
```

Walks the segment in `distance(a, b)` equal steps and rounds each point to a hex,
so the result has `distance(a, b) + 1` hexes and each is adjacent to the previous.

When the segment runs exactly along the border between two hexes, rounding is
ambiguous. The [[Nudge]] pushes the line by an infinitesimal amount to one side so
the choice is consistent: `Plus` is the default for lines and pushes,
[[LineOfSight.isClear]] traces both sides.

Implementation: exact fractions `x / n` plus a symbolic `c * eps` term
(`roundNudged`, `roundingError`, `lerpRound` in Hex.cpp). The eps term only breaks
exact ties, so it is the integer twin of the C# `+1e-6`.

## Parameters
| Name | Meaning |
|---|---|
| `a`, `b` | end points |
| `nudge` | which side wins on an exact border |

## Returns
`{a}` when `a == b`, otherwise `distance(a, b) + 1` hexes from `a` to `b`.

## See also
- [[HexMath]]
