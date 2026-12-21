---
tags:
  - rules/api
  - rules/event
---

# Pushed

```cpp
struct Pushed { int hero; Hex from; Hex to; int hexes; };
```
> `Game::Rules::Pushed` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Knockback travelled `hexes` hexes. Before a fall, `to` is the last hex before the chasm.

**Protocol:** `EV pushed <seat> <from> <to> <hexes>`

**Emitted by:** [[Combat.apply]]
