---
tags:
  - rules/api
  - rules/event
---

# HeroPicked

```cpp
struct HeroPicked { int seat; HeroId hero; };
```
> `Game::Rules::HeroPicked` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · its own protocol message

A seat picked.

**Protocol:** `HERO_PICKED <seat> <hero_id>` to both; then `PICK_TURN` for seat 1 or the round start

**Emitted by:** [[Match.pick]]
