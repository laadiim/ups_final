---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::pushResistance`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
int pushResistance() const;
```

Anchor count: subtracted from every push before it is resolved (§13.3).

## Notes
Cached; recomputed by [[HeroState.recomputeDerived]] whenever upgrades change and at [[HeroState.resetForRound]].

## See also
- [[HeroState]]
