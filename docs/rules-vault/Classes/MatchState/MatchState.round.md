---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "public method"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::round`

> Part of [[MatchState]] · public method · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
RoundState *round();
const RoundState *round() const;
```

The current (or just finished) round, `nullptr` before the first.

## See also
- [[MatchState]]
