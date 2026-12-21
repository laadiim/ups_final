---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::useAbility`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
Error useAbility(Hex target, std::vector<Event> &events);
```

Checks: not used this turn and [[Ability.canUse]] → else `AbilityUnavailable`;
`target` in [[Ability.targets]] → else `IllegalTarget`. Then marks it used, emits
`AbilityUsed`, runs [[Ability.execute]] and sets the cooldown to
[[HeroState.abilityCooldown]].

## Returns
`None`, `RoundOver`, `AbilityUnavailable`, or `IllegalTarget`.

## Events appended
`AbilityUsed`, then whatever the ability appends.

## See also
- [[RoundState]]
