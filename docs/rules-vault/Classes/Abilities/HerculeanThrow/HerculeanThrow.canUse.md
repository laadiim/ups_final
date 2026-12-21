---
tags:
  - rules/method
  - rules/HerculeanThrow
owner: "[[HerculeanThrow]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `HerculeanThrow::canUse`

> Part of [[HerculeanThrow]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/HerculeanThrow.cpp`

```cpp
bool canUse(const RoundState &round, const HeroState &hero) const override;
```

[[HeroState.abilityReady]] **and** adjacent to the enemy.

## See also
- [[HerculeanThrow]]
