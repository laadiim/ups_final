---
tags:
  - rules/api
  - rules/event
---

# Sliced

```cpp
struct Sliced { int attacker; int defender; int raw; };
```
> `Game::Rules::Sliced` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

The step was a slice; the damage events follow.

**Protocol:** `EV sliced <attacker> <defender> <raw>`

**Emitted by:** [[RoundState.step]]
