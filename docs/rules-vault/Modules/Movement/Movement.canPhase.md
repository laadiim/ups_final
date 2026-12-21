---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::canPhase`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
bool canPhase(const RoundState &round, const HeroState &hero, Hex target);
```

Once per turn, straight through one boulder or the Omphalos onto a passable, enemy-free hex beyond, affordable with MP.

## See also
- [[Movement]]
