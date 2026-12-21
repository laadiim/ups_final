---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::stepCost`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
int stepCost(const Board &board, const HeroState &hero, Hex target);
```

MP to step onto `target` for this hero (Sure-footed / Winged Sandals make scree 1).

## Returns
[[kImpassableCost]] if impassable.

## See also
- [[Movement]]
