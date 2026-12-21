---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::screeCost`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
int screeCost() const;
```

1 with Sure-footed or Winged Sandals, otherwise `RulesConfig::screeCost`.

## Notes
Cached; recomputed by [[HeroState.recomputeDerived]] whenever upgrades change and at [[HeroState.resetForRound]].

## See also
- [[HeroState]]
