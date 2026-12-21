---
tags:
  - rules/api
  - rules/event
---

# RoundStarted

```cpp
struct RoundStarted { int round; int firstPlayer; };
```
> `Game::Rules::RoundStarted` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · its own protocol message

A new round on a new map. The first turn's events follow in the same result.

**Protocol:** `ROUND_START <round> <first>` + `SNAPSHOT` to both

**Emitted by:** [[Match.startRound]]
