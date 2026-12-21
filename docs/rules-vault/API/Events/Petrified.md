---
tags:
  - rules/api
  - rules/event
---

# Petrified

```cpp
struct Petrified { int hero; };
```
> `Game::Rules::Petrified` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

Gorgon's Gaze: zero MP next turn.

**Protocol:** `EV petrified <seat>`

**Emitted by:** [[GorgonsGaze.execute]]
