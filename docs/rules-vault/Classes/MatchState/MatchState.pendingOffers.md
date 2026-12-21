---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::pendingOffers`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
const std::vector<UpgradeOffer> &pendingOffers() const;
```

Offers waiting for a decision (round end or shrine). May include satisfied 0-pick offers; filter with [[Match.openOffers]].

## See also
- [[MatchState]]
