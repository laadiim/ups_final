---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::openOffers`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
std::vector<const UpgradeOffer *> openOffers(int seat) const;
```

Unsatisfied offers owned by `seat`.

## Notes
Pointers into [[MatchState.pendingOffers]]; invalidated by the next `apply`.

## See also
- [[Match]]
