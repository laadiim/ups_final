---
tags:
  - rules/api
  - rules/event
---

# OfferOpened

```cpp
struct OfferOpened { int offerId; int player; int picks; OfferReason reason; std::vector<UpgradeId> choices; };
```
> `Game::Rules::OfferOpened` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · its own protocol message

A player is offered upgrades. **Only the owner may see the choices.**

**Protocol:** `OFFER <id> <picks> <reason> <list<upgrade_id>>` to `player` only; `OPPONENT_CHOOSING <player>` to the other

**Emitted by:** [[Match.announceOffer]]
