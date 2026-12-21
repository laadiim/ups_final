---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "private"
header: "server/src/rules/Match.hpp"
---

# `Match::endMatch`

> Part of [[Match]] · private · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
void endMatch(int winner, MatchEndReason reason, std::vector<Event> &events);
```

Phase → `Over`, records winner and reason, appends `MatchEnded`.

## See also
- [[Match]]
