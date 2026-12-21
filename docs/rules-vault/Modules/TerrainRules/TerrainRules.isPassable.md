---
tags:
  - rules/function
  - rules/TerrainRules
owner: "[[TerrainRules]]"
kind: "public function"
header: "server/src/rules/Terrain.hpp"
---

# `Game::Rules::isPassable`

> Part of [[TerrainRules]] · public function · `server/src/rules/Terrain.hpp`

```cpp
constexpr bool isPassable(Terrain t);
```

A hero may walk onto it: Open, Scree, Shrine.

## Notes
A chasm cannot be walked onto, but a push still enters it (R8), so `isPassable` and `blocksPush` are different questions.

## See also
- [[TerrainRules]]
- [[Board.isPassable]]
