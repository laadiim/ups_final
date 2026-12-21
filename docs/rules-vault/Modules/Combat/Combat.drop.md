---
tags:
  - rules/function
  - rules/Combat
owner: "[[Combat]]"
kind: "public function"
header: "server/src/rules/Combat.hpp"
---

# `Combat::drop`

> Part of [[Combat]] · public function · `server/src/rules/Combat.hpp` · `server/src/rules/Combat.cpp`

```cpp
void drop(RoundState &round, HeroState &target, std::vector<Event> &events);
```

A hero on a ring as it falls into the sea (§8): chasm damage through the defences, no source and no push, then lands on the nearest free hex.

## Events appended
`Fell`, `Damaged`, maybe `RoundEnded`.

## See also
- [[Combat]]
