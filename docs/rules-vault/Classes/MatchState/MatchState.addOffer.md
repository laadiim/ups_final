---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "private"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::addOffer`

> Part of [[MatchState]] · private · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
UpgradeOffer &addOffer(int player, std::vector<UpgradeId> choices, int picks, OfferReason reason);
```

Appends an offer with the next id (from 1). `picks` is clamped to the number of choices.

## See also
- [[MatchState]]
