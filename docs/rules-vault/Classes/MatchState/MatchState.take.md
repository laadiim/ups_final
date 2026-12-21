---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::take`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
Error take(int offerId, UpgradeId id);
```

Takes one upgrade from a pending offer and gives it to the offer's player.

## Returns
`None`; `UnknownOffer` (no such pending offer); `OfferClosed` (already satisfied); `NotOffered` (not a choice, or already taken from this offer).

## Side effects
[[HeroState.addUpgrade]]; the offer is removed once satisfied.

## Notes
Does not check **who** takes; [[Match.take]] checks ownership first.

## See also
- [[MatchState]]
