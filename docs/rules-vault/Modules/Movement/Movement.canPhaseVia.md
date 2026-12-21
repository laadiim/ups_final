---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "internal (anonymous namespace)"
header: "server/src/rules/Movement.hpp"
---

# `Movement::canPhaseVia`

> Part of [[Movement]] · internal (anonymous namespace) · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
bool canPhaseVia(const Board &board, Hex through, Hex target, Hex enemy);
```

`through` is a boulder/Omphalos, `target` passable and not the enemy.

## See also
- [[Movement]]
