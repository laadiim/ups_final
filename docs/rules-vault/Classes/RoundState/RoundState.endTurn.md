---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::endTurn`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
void endTurn(std::vector<Event> &events);
```

A ring collapses when `turn >= collapseStart && (turn - collapseStart) % collapseEvery == 0`.
When `turn >= roundDeadlineTurn()` the round ends by [[RoundState.resolveDeadline]].
Does **not** begin the next turn; [[Match]] calls [[RoundState.beginTurn]] right after.

## Events appended
`TurnEnded`, maybe `RingCollapsed` (+ `Fell`/`Damaged` for heroes on it, maybe `RoundEnded`), maybe `RoundEnded` by deadline.

## See also
- [[RoundState]]
