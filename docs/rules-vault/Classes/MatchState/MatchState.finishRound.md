---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::finishRound`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
const std::vector<UpgradeOffer> &finishRound();
```

Does nothing unless the round is over. Clears `pendingOffers`. Then:
- **Draw:** nothing is awarded, no offers (the round is replayed).
- Otherwise `++roundsWon[winner]`, `initiative = loser`.
- If that ends the match: no offers.
- Else, with `Random(mixSeed({seed, roundNumber, 0x0FFE}))`:
  - winner: `koWinPicks` of `koWinOffers` Common (`RoundWon`);
  - loser: `koLossPicks` of 2 Common + the signature (until owned, if live) or a Greater + another Greater (`KnockedOut`).

## Returns
The new pending offers.

## See also
- [[MatchState]]
