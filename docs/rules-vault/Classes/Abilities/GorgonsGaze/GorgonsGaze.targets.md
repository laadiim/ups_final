---
tags:
  - rules/method
  - rules/GorgonsGaze
owner: "[[GorgonsGaze]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `GorgonsGaze::targets`

> Part of [[GorgonsGaze]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/GorgonsGaze.cpp`

```cpp
std::vector<Hex> targets(const RoundState &round, const HeroState &hero) const override;
```

`{enemy position}` if within `abilityRange` and [[LineOfSight.isClear]], else empty.

## See also
- [[GorgonsGaze]]
