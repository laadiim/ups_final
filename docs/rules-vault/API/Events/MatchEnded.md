---
tags:
  - rules/api
  - rules/event
---

# MatchEnded

```cpp
struct MatchEnded { int winner; MatchEndReason reason; };
```
> `Game::Rules::MatchEnded` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · its own protocol message

The match is over.

**Protocol:** `MATCH_ENDED <winner> <w0> <w1> <rounds|forfeit>`; room closes, both to lobby

**Emitted by:** [[Match.endMatch]]
