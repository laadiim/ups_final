---
tags:
  - rules/function
  - rules/HexMath
owner: "[[HexMath]]"
kind: "public function"
header: "server/src/rules/Hex.hpp"
---

# `Game::Rules::distance`

> Part of [[HexMath]] · public function · `server/src/rules/Hex.hpp` · `server/src/rules/Hex.cpp`

```cpp
int distance(Hex a, Hex b);
```

Hex distance (number of steps) between two hexes.

## Returns
`(a - b).length()`.

## See also
- [[HexMath]]
- [[Hex.length]]
