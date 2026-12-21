---
tags:
  - rules/function
  - rules/MapGenerator
owner: "[[MapGenerator]]"
kind: "public function"
header: "server/src/rules/MapGenerator.hpp"
---

# `MapGenerator::validate`

> Part of [[MapGenerator]] · public function · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

```cpp
bool validate(const Board &board);
```

1. connectivity: from startA you can walk to startB and both shrines (exactly 2 shrines)
2. breathing room: start hexes and their neighbours passable
3. no chasm within `chasmStartClearance` of a start
4. at most `maxImpassablePercent` % impassable
5. (not in the GDD) at least two passable hexes on ring 1, so falling heroes have somewhere to land at the end

## See also
- [[MapGenerator]]
