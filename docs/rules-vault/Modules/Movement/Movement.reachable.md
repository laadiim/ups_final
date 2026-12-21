---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::reachable`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
std::map<Hex, int> reachable(const RoundState &round, const HeroState &hero);
```

Every hex reachable with the MP in hand and the cheapest cost to get there (Dijkstra over (hex, sandals spent)).

## Notes
For highlighting only — movement is still sent one step at a time. Not part of the protocol; a client could compute it from OPTIONS steps only one ply deep.

## See also
- [[Movement]]
