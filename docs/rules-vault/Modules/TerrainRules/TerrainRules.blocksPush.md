---
tags:
  - rules/function
  - rules/TerrainRules
owner: "[[TerrainRules]]"
kind: "public function"
header: "server/src/rules/Terrain.hpp"
---

# `Game::Rules::blocksPush`

> Part of [[TerrainRules]] · public function · `server/src/rules/Terrain.hpp`

```cpp
constexpr bool blocksPush(Terrain t);
```

Stops a push; the rest of the push turns into slam damage (R6). Boulder and Omphalos.

## See also
- [[TerrainRules]]
- [[Board.stopsPush]]
- [[Combat.resolve]]
