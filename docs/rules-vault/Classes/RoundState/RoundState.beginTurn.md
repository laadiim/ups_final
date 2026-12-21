---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::beginTurn`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
void beginTurn(std::vector<Event> &events);
```

In order:
1. `++turn`, reset `slicesUsed` and `abilityUsedThisTurn`.
2. Active hero: `++ownTurnsTaken`, `previousTurnStart = turnStartHex`, `turnStartHex = position`, sandals refreshed.
3. Cooldown ticks down by one (own turns, §7.3).
4. MP = `mpPerTurn()` + Second's Step (+1 on global turn 2) + Metis (+1 if Odysseus is not adjacent to the enemy).
5. Gorgon's Gaze: MP forced to 0 after all bonuses, flag cleared.
6. Shrine claim if the hero is standing on one in the opponent's half.

## Events appended
`ParityFlipped` (Achilles only), `TurnBegan`, then possibly `ShrineClaimed`.

## Notes
No-op when the round is over. [[Match]] opens a shrine offer for each `ShrineClaimed` in the appended events.

## See also
- [[RoundState]]
