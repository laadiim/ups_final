---
tags:
  - rules/api
  - rules/event
---

# RingCollapsed

```cpp
struct RingCollapsed { int radius; std::vector<Hex> hexes; };
```
> `Game::Rules::RingCollapsed` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

The ring fell and is chasm now; `Fell`/`Damaged` follow for heroes standing on it.

**Protocol:** `EV ring_collapsed <radius> <list<hex>>`

**Emitted by:** [[RoundState.collapse]]
