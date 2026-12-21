---
tags:
  - rules/method
  - rules/Ability
owner: "[[Ability]]"
kind: "pure virtual"
header: "server/src/rules/abilities/Ability.hpp"
---

# `Ability::canUse`

> Part of [[Ability]] · pure virtual · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
virtual bool canUse(const RoundState &round, const HeroState &hero) const = 0;
```

Off cooldown and anything else the ability needs (e.g. adjacency for the throw).

## Notes
Does not know whether the ability was already used this turn; [[RoundState.useAbility]] and [[Match.options]] check that separately.

## See also
- [[Ability]]
