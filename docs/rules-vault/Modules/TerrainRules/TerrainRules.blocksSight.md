---
tags:
  - rules/function
  - rules/TerrainRules
owner: "[[TerrainRules]]"
kind: "public function"
header: "server/src/rules/Terrain.hpp"
---

# `Game::Rules::blocksSight`

> Part of [[TerrainRules]] · public function · `server/src/rules/Terrain.hpp`

```cpp
constexpr bool blocksSight(Terrain t);
```

Blocks line of sight (R11). Boulder and Omphalos; chasm, scree and shrine do not.

## See also
- [[TerrainRules]]
- [[Board.blocksSight]]
- [[LineOfSight.isClear]]
