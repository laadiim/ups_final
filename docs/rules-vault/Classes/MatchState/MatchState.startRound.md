---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::startRound`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
RoundState &startRound();
```

New island and both heroes reset to full health with every ability ready (§2.3).

## Side effects
`++roundNumber`; board = [[MapGenerator.generate]] with seed `mixSeed({seed, roundNumber})`; heroes reset to their starts; a new [[RoundState]] with `initiative` first.

## Notes
Does not begin the first turn; [[Match.startRound]] does.

## See also
- [[MatchState]]
