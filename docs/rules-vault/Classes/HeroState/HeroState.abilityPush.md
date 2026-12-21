---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::abilityPush`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
int abilityPush() const;
```

Ability push after signatures. The push of an ability is passed to [[Combat.apply]] as `extraPush = abilityPush - abilityDamage`.

## Notes
Cached; recomputed by [[HeroState.recomputeDerived]] whenever upgrades change and at [[HeroState.resetForRound]].

## See also
- [[HeroState]]
