---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "constructor"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::RoundState`

> Part of [[RoundState]] · constructor · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
RoundState(Board board, std::array<HeroState, 2> &heroes, int firstPlayer);
```

Starts a round on `board` with `firstPlayer & 1` active. Registers every shrine hex as unclaimed.

## Notes
Turn is 0 until the first [[RoundState.beginTurn]]. Heroes must already be reset ([[HeroState.resetForRound]]).

## See also
- [[RoundState]]
