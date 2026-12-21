---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::act`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
Result act(int seat, const Action &action);
```

1. phase is `Playing` → else `WrongPhase`
2. `seat` is active → else `NotYourTurn`
3. no open shrine offer → else `OfferPending`
4. round not over → else `RoundOver`
5. the move itself → [[RoundState.step]] / [[RoundState.phase]] / [[RoundState.useAbility]]
   or [[RoundState.endTurn]] + [[RoundState.beginTurn]] (+ shrine offers)
6. [[Match.afterAction]]

## See also
- [[Match]]
