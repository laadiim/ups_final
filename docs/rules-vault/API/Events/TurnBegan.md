---
tags:
  - rules/api
  - rules/event
---

# TurnBegan

```cpp
struct TurnBegan { int hero; int turn; int movePoints; };
```
> `Game::Rules::TurnBegan` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

A turn started; `movePoints` already includes every bonus and Gorgon's Gaze.

**Protocol:** `EV turn_began <seat> <turn> <mp>`

**Emitted by:** [[RoundState.beginTurn]]
