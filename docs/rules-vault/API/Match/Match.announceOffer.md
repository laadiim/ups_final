---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::announceOffer`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
void announceOffer(const UpgradeOffer &offer, std::vector<Event> &events);
```

Records the offer's owner and appends `OfferOpened` if it has picks.

## See also
- [[Match]]
