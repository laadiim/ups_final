---
tags:
  - rules/api
  - rules/enum
---

# Error

```cpp
enum class Error : std::uint8_t {
  None, WrongPhase, NotYourTurn, RoundOver, HeroUnavailable,
  OfferPending, UnknownOffer, OfferClosed, NotOffered,
  IllegalStep, IllegalPhase, AbilityUnavailable, IllegalTarget,
};
```
> `Game::Rules::Error` · `server/src/rules/Error.hpp`

Why the rules refused an action. **A refused action never changes the state.** Names
follow the protocol codes (§12.3) so the network layer maps them one to one — full table
in [[Error mapping]].
