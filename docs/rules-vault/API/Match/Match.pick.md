---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::pick`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
Result pick(int seat, HeroId hero);
```

Hero select. After seat 1 picks, creates the [[MatchState]] and starts round 1.

## Returns
`WrongPhase`, `NotYourTurn`, `HeroUnavailable`, or ok.

## Events appended
`HeroPicked`; after the second pick also `RoundStarted`, `TurnBegan` (+ `ParityFlipped`).

## See also
- [[Match]]
