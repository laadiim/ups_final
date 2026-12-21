---
tags:
  - rules/api
  - rules/event
---

# Slammed

```cpp
struct Slammed { int hero; Hex into; int damage; };
```
> `Game::Rules::Slammed` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

The rest of a push became damage against the stopper at `into` (R5).

**Protocol:** `EV slammed <seat> <into> <damage>`

`into` is the obstacle's hex. When the obstacle is the **edge of the board**, `into` is
the hex just outside it, at distance `radius + 1` ([[Combat.apply]] computes `from +
direction × (pushed + 1)`). It is the only event hex that may be off the board (spec
§9.2); the [[Client]] accepts `radius + 1` for this field only ([[GameModel]]).

**Emitted by:** [[Combat.apply]]
