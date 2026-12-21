---
tags:
  - rules/function
  - rules/MapGenerator
owner: "[[MapGenerator]]"
kind: "internal (anonymous namespace)"
header: "server/src/rules/MapGenerator.hpp"
---

# `MapGenerator::placeShrine`

> Part of [[MapGenerator]] · internal (anonymous namespace) · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

```cpp
void placeShrine(Board &, Random &, const std::vector<Hex> &half, const RulesConfig &);
```

Picks an open hex in the shrine band with at least 3 passable neighbours.

## See also
- [[MapGenerator]]
