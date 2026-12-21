---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::afterAction`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
void afterAction(std::vector<Event> &events);
```

If the round is over: score it; end the match, or announce offers (→ `Upgrades`), or replay a draw at once.

## See also
- [[Match]]
