---
tags:
  - rules/api
  - rules/event
---

# ShrineClaimed

```cpp
struct ShrineClaimed { int hero; Hex where; };
```
> `Game::Rules::ShrineClaimed` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Claimed at the start of the hero's turn; an [[OfferOpened]] with reason `Shrine` follows in the same result.

**Protocol:** `EV shrine_claimed <seat> <hex>`

**Emitted by:** [[RoundState.tryClaimShrine]]
