---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::inHeel`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
bool inHeel() const;
```

`isAchilles() && max(ownTurnsTaken, 1) % 2 == 1`. Before his first turn of the round
he counts as in Heel; the GDD does not say, and the alternative would give an Achilles
who moves second a free invulnerable turn. Always false for other heroes.

## Notes
SNAPSHOT `parita`: `heel` / `ichor` / `-` (non-Achilles).

## See also
- [[HeroState]]
