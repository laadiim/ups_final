---
tags:
  - rules/constant
---

# kDirections

```cpp
inline constexpr std::array<Hex, 6> kDirections{{
    {+1, 0}, {+1, -1}, {0, -1}, {-1, 0}, {-1, +1}, {0, +1},
}};
```
> Declared in `server/src/rules/Hex.hpp`. Constant of [[Hex]] / [[HexMath]].

The six unit directions, in the order of the protocol: **E, NE, NW, W, SW, SE**
(index 0 to 5). Every "direction" parameter in the rules (pushes, [[Combat.resolve]],
[[HexMath.unitStep]]) is one of these values, not an index.
