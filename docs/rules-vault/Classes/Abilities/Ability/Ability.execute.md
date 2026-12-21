---
tags:
  - rules/method
  - rules/Ability
owner: "[[Ability]]"
kind: "pure virtual"
header: "server/src/rules/abilities/Ability.hpp"
---

# `Ability::execute`

> Part of [[Ability]] · pure virtual · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
virtual void execute(RoundState &round, HeroState &hero, Hex target, std::vector<Event> &events) const = 0;
```

Carries the ability out. Only called with a target from `targets()`.

## Notes
The cooldown and `AbilityUsed` event are handled by [[RoundState.useAbility]], not here.

## See also
- [[Ability]]
