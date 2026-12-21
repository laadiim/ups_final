---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::phase`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
Error phase(Hex target, std::vector<Event> &events);
```

Winged Sandals: Perseus passes through one boulder (or the Omphalos) to the hex beyond, once per turn. Never a slice.

## Returns
`None`, `RoundOver`, or `IllegalPhase`.

## Events appended
`Phased`.

## Side effects
Pays [[Movement.phaseCost]], sets `sandalsUsedThisTurn`.

## See also
- [[RoundState]]
- [[Movement.canPhase]]
