---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::canStep`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
bool canStep(const RoundState &round, const HeroState &hero, Hex target);
```

R12: one step into an adjacent, on-board, passable hex not occupied by the enemy, affordable with the MP left.

## Notes
Checks `contains` first, so any `target` is safe. False once the round is over.

## See also
- [[Movement]]
