---
tags:
  - rules/api
  - rules/enum
---

# MatchEndReason

```cpp
enum class MatchEndReason : std::uint8_t { Rounds, Forfeit };
```
> `Game::Rules::MatchEndReason` · `server/src/rules/Event.hpp`

`Rounds`: a seat won `roundWins` rounds. `Forfeit`: QUIT, LEAVE or long outage ([[Match.forfeit]]). Protocol `rounds` / `forfeit`.
