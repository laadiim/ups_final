---
tags:
  - rules/method
  - rules/GorgonsGaze
owner: "[[GorgonsGaze]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `GorgonsGaze::execute`

> Part of [[GorgonsGaze]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/GorgonsGaze.cpp`

```cpp
void execute(RoundState &round, HeroState &hero, Hex target, std::vector<Event> &events) const override;
```

The flag is consumed by the enemy's next [[RoundState.beginTurn]], which zeroes MP after every bonus.

## Events appended
`Petrified`, then [[Combat.apply]] events if it deals damage (push stays 0).

## See also
- [[GorgonsGaze]]
