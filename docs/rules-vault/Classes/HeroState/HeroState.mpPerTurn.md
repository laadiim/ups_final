---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::mpPerTurn`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
int mpPerTurn() const;
```

`mpBase + Fleet + 2·Windrunner (+1 Swift of Foot)`. Turn bonuses (Second's Step, Metis) and Gorgon's Gaze are applied on top in [[RoundState.beginTurn]].

## Notes
Cached; recomputed by [[HeroState.recomputeDerived]] whenever upgrades change and at [[HeroState.resetForRound]].

## See also
- [[HeroState]]
