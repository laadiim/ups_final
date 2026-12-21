---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::step`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
Error step(Hex target, std::vector<Event> &events);
```

Legal iff [[Movement.canStep]]. Pays [[Movement.stepCost]] MP and moves. If the hero
was adjacent to the enemy before **and** after the step and fewer than `sliceCap`
slices were dealt this turn, it is a **slice**: raw = [[HeroState.effectiveSliceDamage]],
pushed straight away from the attacker's landing hex, +1 push with Momentum on the
first slice of the turn. Resolved through [[Combat.apply]].

## Returns
`None`, `RoundOver`, or `IllegalStep`.

## Events appended
`Stepped`; for a slice also `Sliced` followed by the [[Combat.apply]] events (`Pushed`/`Slammed`/`Fell`, `Damaged`, maybe `RoundEnded`).

## See also
- [[RoundState]]
