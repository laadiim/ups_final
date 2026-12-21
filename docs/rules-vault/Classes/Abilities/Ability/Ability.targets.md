---
tags:
  - rules/method
  - rules/Ability
owner: "[[Ability]]"
kind: "pure virtual"
header: "server/src/rules/abilities/Ability.hpp"
---

# `Ability::targets`

> Part of [[Ability]] · pure virtual · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
virtual std::vector<Hex> targets(const RoundState &round, const HeroState &hero) const = 0;
```

Hexes the player may pick. The client highlights exactly these (OPTIONS `ABILITY`).

## Returns
Empty when not usable.

## See also
- [[Ability]]
