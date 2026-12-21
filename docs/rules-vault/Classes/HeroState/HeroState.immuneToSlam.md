---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::immuneToSlam`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
bool immuneToSlam() const;
```

Tower Shield, Bulwark or Ironhide: slam damage is zeroed. Falls still hurt.

## Notes
Cached; recomputed by [[HeroState.recomputeDerived]] whenever upgrades change and at [[HeroState.resetForRound]].

## See also
- [[HeroState]]
