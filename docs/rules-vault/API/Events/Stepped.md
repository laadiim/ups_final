---
tags:
  - rules/api
  - rules/event
---

# Stepped

```cpp
struct Stepped { int hero; Hex from; Hex to; int cost; };
```
> `Game::Rules::Stepped` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

The hero moved one step, or dashed (Myrmidon Charge, `cost` 0).

**Protocol:** `EV stepped <seat> <from> <to> <cost>`

**Emitted by:** [[RoundState.step]]
