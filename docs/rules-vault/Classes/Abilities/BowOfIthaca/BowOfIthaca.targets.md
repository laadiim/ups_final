---
tags:
  - rules/method
  - rules/BowOfIthaca
owner: "[[BowOfIthaca]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `BowOfIthaca::targets`

> Part of [[BowOfIthaca]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/BowOfIthaca.cpp`

```cpp
std::vector<Hex> targets(const RoundState &round, const HeroState &hero) const override;
```

`{enemy position}` if within `abilityRange` and [[LineOfSight.isClear]], else empty.

## See also
- [[BowOfIthaca]]
