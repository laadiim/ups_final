---
tags:
  - rules/api
  - rules/event
---

# ParityFlipped

```cpp
struct ParityFlipped { int hero; bool inHeel; };
```
> `Game::Rules::ParityFlipped` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Achilles' parity at the start of his turn (sent every Achilles turn, before `TurnBegan`).

**Protocol:** `EV parity <seat> <heel>`

**Emitted by:** [[RoundState.beginTurn]]
