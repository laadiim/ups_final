---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::roundNumber`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
int roundNumber() const;
```

From 1 once the first round started. Draws count as rounds (they are replayed with a new number).

## See also
- [[MatchState]]
