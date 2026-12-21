---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::shrineOffer`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
const UpgradeOffer &shrineOffer(int player);
```

A shrine pays out the moment it is claimed, mid-round (§10.3): `shrinePicks` of `shrineOffers` Common.

## Notes
Seeded by `mixSeed({seed, roundNumber, player, 0x5417})`.

## See also
- [[MatchState]]
