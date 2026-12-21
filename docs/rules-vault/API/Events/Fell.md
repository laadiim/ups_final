---
tags:
  - rules/api
  - rules/event
---

# Fell

```cpp
struct Fell { int hero; Hex into; Hex landedOn; };
```
> `Game::Rules::Fell` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Pushed into a chasm (or standing on a falling ring) and put back on the nearest free hex (R8).

**Protocol:** `EV fell <seat> <into> <landed_on>`

**Emitted by:** [[Combat.apply]]
