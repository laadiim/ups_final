---
tags:
  - rules/api
  - rules/event
---

# RoundEnded

```cpp
struct RoundEnded { std::optional<int> winner; RoundEndReason reason; };
```
> `Game::Rules::RoundEnded` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

The round is over. Scores in [[MatchState.roundsWon]] are already updated when `apply` returns.

**Protocol:** `EV round_ended <winner|-> <reason>`, then after the block `ROUND_RESULT <winner|-> <reason> <w0> <w1>`

**Emitted by:** [[RoundState.endRound]]
