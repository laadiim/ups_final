---
tags:
  - rules/function
  - rules/Combat
owner: "[[Combat]]"
kind: "public function"
header: "server/src/rules/Combat.hpp"
---

# `Combat::resolve`

> Part of [[Combat]] · public function · `server/src/rules/Combat.hpp` · `server/src/rules/Combat.cpp`

```cpp
DamageOutcome resolve(const Board &board, const HeroState &target, const HeroState &other, int raw, Hex direction, const RulesConfig &rules, int extraPush = 0);
```

1. push = `clamp(raw - pushResistance + extraPush, 0, maxPush)`
2. walk the push hex by hex in `direction`: a stopper ([[Board.stopsPush]] or the
   `other` hero) ends it with slam = `min(remaining, slamCap) * slamDamage`; a chasm
   ends it with a fall.
3. slam zeroed if [[HeroState.immuneToSlam]].
4. total = raw + (fell ? chasmDamage : slam)
5–7. reductions with floors, Heel ×2, Ichor → 0.
8. after a fall the target lands on [[Board.nearestFreeHex]] (avoiding `other`).

## Parameters
| Name | Meaning |
|---|---|
| `direction` | one of [[kDirections]] |
| `extraPush` | added to the push only (Momentum, abilities whose push differs from their damage); may be negative |
| `other` | the other hero, who blocks the push |

## Returns
[[DamageOutcome]].

## See also
- [[Combat]]
