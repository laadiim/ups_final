---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::maxPush`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
int maxPush() const;
```

1 with Tower Shield (Ajax) or Bulwark, otherwise `INT_MAX`. Caps a push instead of shortening it.

## Notes
Cached; recomputed by [[HeroState.recomputeDerived]] whenever upgrades change and at [[HeroState.resetForRound]].

## See also
- [[HeroState]]
