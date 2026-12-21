---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::options`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
Options options(int seat) const;
```

Empty unless phase is `Playing`, the round is running, it is `seat`'s turn and they
have no open shrine offer. Fills `steps` ([[Movement.legalSteps]]), `slices` with
previews ([[Movement.legalSlices]] + [[Combat.previewSlice]]), `phases`
([[Movement.legalPhases]]) and the ability ([[Ability.canUse]], [[Ability.targets]],
not already used this turn). `abilityUsable` is false when there are no targets.

## Returns
[[Options]]. `END_TURN` is always legal on your turn and is not listed.

## See also
- [[Match]]
- [[Building OPTIONS]]
