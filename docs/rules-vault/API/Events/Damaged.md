---
tags:
  - rules/api
  - rules/event
---

# Damaged

```cpp
struct Damaged { int hero; int raw; int extra; int wound; int healthAfter; };
```
> `Game::Rules::Damaged` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Result of the damage pipeline: raw, slam or chasm on top, the wound after defences, health left (absolute).

**Protocol:** `EV damaged <seat> <raw> <extra> <wound> <hp_after>`

**Emitted by:** [[Combat.apply]]
