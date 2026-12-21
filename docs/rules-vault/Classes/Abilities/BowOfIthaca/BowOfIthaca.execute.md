---
tags:
  - rules/method
  - rules/BowOfIthaca
owner: "[[BowOfIthaca]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `BowOfIthaca::execute`

> Part of [[BowOfIthaca]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/BowOfIthaca.cpp`

```cpp
void execute(RoundState &round, HeroState &hero, Hex target, std::vector<Event> &events) const override;
```

[[Combat.apply]] with `abilityDamage`, direction [[HexMath.pushDirection]] from Odysseus to the target, `extraPush = abilityPush - abilityDamage`.

## Events appended
The [[Combat.apply]] events.

## See also
- [[BowOfIthaca]]
