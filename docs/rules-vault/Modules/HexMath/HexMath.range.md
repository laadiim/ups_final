---
tags:
  - rules/function
  - rules/HexMath
owner: "[[HexMath]]"
kind: "public function"
header: "server/src/rules/Hex.hpp"
---

# `Game::Rules::range`

> Part of [[HexMath]] · public function · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
std::vector<Hex> range(int radius);
```

That order is exactly the order of the protocol's terrain string (§2), and the
order of [[Board.hexes]].

## Returns
`3·radius·(radius+1) + 1` hexes (61 for radius 4).

## See also
- [[HexMath]]
