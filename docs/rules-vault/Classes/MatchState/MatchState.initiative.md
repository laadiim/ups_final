---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::initiative`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
int initiative() const;
```

Seat that takes the first turn of the **next** round. The loser of a round moves first in the next (§2.3).

## See also
- [[MatchState]]
