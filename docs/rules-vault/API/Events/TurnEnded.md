---
tags:
  - rules/api
  - rules/event
---

# TurnEnded

```cpp
struct TurnEnded { int hero; int turn; };
```
> `Game::Rules::TurnEnded` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

The turn ended; unspent MP are gone.

**Protocol:** `EV turn_ended <seat> <turn>`

**Emitted by:** [[RoundState.endTurn]]
