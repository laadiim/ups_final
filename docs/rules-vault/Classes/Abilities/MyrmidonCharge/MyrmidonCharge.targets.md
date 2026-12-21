---
tags:
  - rules/method
  - rules/MyrmidonCharge
owner: "[[MyrmidonCharge]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `MyrmidonCharge::targets`

> Part of [[MyrmidonCharge]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/MyrmidonCharge.cpp`

```cpp
std::vector<Hex> targets(const RoundState &round, const HeroState &hero) const override;
```

Walks each direction from Achilles: if the next hex is the enemy, the current hex is
added and the walk stops; if it is impassable the walk stops; otherwise the hex is
added and the walk continues.

## See also
- [[MyrmidonCharge]]
