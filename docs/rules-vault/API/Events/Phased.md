---
tags:
  - rules/api
  - rules/event
---

# Phased

```cpp
struct Phased { int hero; Hex from; Hex through; Hex to; int cost; };
```
> `Game::Rules::Phased` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Perseus passed through a boulder.

**Protocol:** `EV phased <seat> <from> <through> <to> <cost>`

**Emitted by:** [[RoundState.phase]]
