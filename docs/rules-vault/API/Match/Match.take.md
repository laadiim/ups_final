---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::take`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
Result take(int seat, const Take &take);
```

Allowed in `Playing` (shrine offer) and `Upgrades`. An offer id this seat never owned
→ `UnknownOffer`; an offer it owned that is gone or full → `OfferClosed` (a refusal,
`FAIL`, not a strike). When the last round-end offer closes, the next round starts.

## Returns
`WrongPhase`, `UnknownOffer`, `OfferClosed`, `NotOffered`, or ok.

## Events appended
`UpgradeTaken`; possibly `RoundStarted` + first-turn events.

## See also
- [[Match]]
