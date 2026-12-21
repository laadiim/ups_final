---
tags:
  - rules/function
  - rules/Combat
owner: "[[Combat]]"
kind: "public function"
header: "server/src/rules/Combat.hpp"
---

# `Combat::apply`

> Part of [[Combat]] · public function · `server/src/rules/Combat.hpp` · `server/src/rules/Combat.cpp`

```cpp
DamageOutcome apply(RoundState &round, HeroState &target, int raw, Hex direction, std::vector<Event> &events, int extraPush = 0);
```

Resolves a hit and applies it: moves the target, subtracts the wound, ends the round on a knockout.

## Events appended
`Pushed` (if it moved), then `Fell` or `Slammed` (if any), then `Damaged`, then `RoundEnded` on a knockout.

## See also
- [[Combat]]
