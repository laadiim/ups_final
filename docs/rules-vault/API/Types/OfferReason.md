---
tags:
  - rules/api
  - rules/enum
---

# OfferReason

```cpp
enum class OfferReason : std::uint8_t { Shrine, RoundWon, KnockedOut };
```
> `Game::Rules::OfferReason` · `server/src/rules/Event.hpp`

Why an upgrade offer was made. Protocol `shrine` / `round_won` / `knocked_out`.
