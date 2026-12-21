---
tags:
  - rules/method
  - rules/HerculeanThrow
owner: "[[HerculeanThrow]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `HerculeanThrow::targets`

> Part of [[HerculeanThrow]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/HerculeanThrow.cpp`

```cpp
std::vector<Hex> targets(const RoundState &round, const HeroState &hero) const override;
```

Stops at a stopper (added if on the board, not if it is the board edge) or after the first chasm hex.

## See also
- [[HerculeanThrow]]
