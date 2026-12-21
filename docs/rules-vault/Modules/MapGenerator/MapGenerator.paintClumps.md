---
tags:
  - rules/function
  - rules/MapGenerator
owner: "[[MapGenerator]]"
kind: "internal (anonymous namespace)"
header: "server/src/rules/MapGenerator.hpp"
---

# `MapGenerator::paintClumps`

> Part of [[MapGenerator]] · internal (anonymous namespace) · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

```cpp
void paintClumps(Board &, Random &, const std::vector<Hex> &half, const std::set<Hex> &guarded, Terrain kind, int budget, int walkLength, const RulesConfig &, Hex start);
```

Seeds a hex in the half and staggers away, painting open hexes; bounded to `budget * 40` attempts.

## See also
- [[MapGenerator]]
