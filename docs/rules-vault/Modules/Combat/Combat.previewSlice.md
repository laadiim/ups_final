---
tags:
  - rules/function
  - rules/Combat
owner: "[[Combat]]"
kind: "public function"
header: "server/src/rules/Combat.hpp"
---

# `Combat::previewSlice`

> Part of [[Combat]] · public function · `server/src/rules/Combat.hpp` · `server/src/rules/Combat.cpp`

```cpp
DamageOutcome previewSlice(const RoundState &round, const HeroState &hero, Hex landing);
```

What a slice would do if the hero stepped onto `landing` (must be adjacent to the enemy). Includes Momentum.

## Notes
Source of OPTIONS `PREVIEW` lines ([[SlicePreview]]). Resolved with the attacker already on `landing`, since a hero blocks knockback.

## See also
- [[Combat]]
