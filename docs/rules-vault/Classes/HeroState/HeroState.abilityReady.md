---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::abilityReady`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
bool abilityReady() const;
```

`cooldownRemaining <= 0`. Only the cooldown; see [[Ability.canUse]] for the full check.

## See also
- [[HeroState]]
