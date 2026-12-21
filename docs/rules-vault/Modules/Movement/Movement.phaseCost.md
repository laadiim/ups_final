---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::phaseCost`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
int phaseCost(const Board &board, const HeroState &hero, Hex target);
```

1 for the boulder + the landing hex's [[Movement.stepCost]]; [[kImpassableCost]] if the landing is impassable.

## See also
- [[Movement]]
