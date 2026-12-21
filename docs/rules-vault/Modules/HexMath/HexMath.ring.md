---
tags:
  - rules/function
  - rules/HexMath
owner: "[[HexMath]]"
kind: "public function"
header: "server/src/rules/Hex.hpp"
---

# `Game::Rules::ring`

> Part of [[HexMath]] · public function · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
std::vector<Hex> ring(int radius);
```

Starts at the SW corner `{-radius, radius}` and walks the six sides in the order of
[[kDirections]]. This order is also the order of hexes in the
[[RingCollapsed]] event.

## Returns
Empty for `radius < 0`, `{{0,0}}` for 0, otherwise `6 * radius` hexes.

## See also
- [[HexMath]]
