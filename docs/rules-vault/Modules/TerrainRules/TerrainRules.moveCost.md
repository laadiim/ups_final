---
tags:
  - rules/function
  - rules/TerrainRules
owner: "[[TerrainRules]]"
kind: "public function"
header: "server/src/rules/Terrain.hpp"
---

# `Game::Rules::moveCost`

> Part of [[TerrainRules]] · public function · `server/src/rules/Terrain.hpp`

```cpp
constexpr int moveCost(Terrain t, const RulesConfig &rules);
```

Move points to step onto this terrain, [[kImpassableCost]] if a hero cannot.

## Returns
1 for Open/Shrine, `rules.screeCost` for Scree, `kImpassableCost` otherwise.

## Notes
Does **not** know about Sure-footed or Winged Sandals; for a specific hero use [[Movement.stepCost]].

## See also
- [[TerrainRules]]
