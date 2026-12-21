---
tags:
  - rules/method
  - rules/HerculeanThrow
owner: "[[HerculeanThrow]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `HerculeanThrow::execute`

> Part of [[HerculeanThrow]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/HerculeanThrow.cpp`

```cpp
void execute(RoundState &round, HeroState &hero, Hex target, std::vector<Event> &events) const override;
```

Direction = [[HexMath.pushDirection]] from the enemy to `target`. If the target is a
stopper or has one right behind it, the push is the full `reach` (rest becomes slam);
otherwise exactly the distance. Applied through [[Combat.apply]] with an `extraPush`
that compensates for Anchor, so the push is exactly as chosen.

## Events appended
The [[Combat.apply]] events.

## See also
- [[HerculeanThrow]]
