---
tags:
  - rules/function
  - rules/MapGenerator
owner: "[[MapGenerator]]"
kind: "public function"
header: "server/src/rules/MapGenerator.hpp"
---

# `MapGenerator::floodFill`

> Part of [[MapGenerator]] · public function · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

```cpp
std::set<Hex> floodFill(const Board &board, Hex from);
```

Passable hexes reachable from `from` by walking (empty if `from` is impassable).

## See also
- [[MapGenerator]]
