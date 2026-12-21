---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "public method"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::turnsUntilCollapse`

> Part of [[RoundState]] · public method · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
std::optional<int> turnsUntilCollapse() const;
```

Turns left before the next ring falls (0 = falls at the end of this turn); empty once the shore is done (§14).

## Notes
SNAPSHOT `tahů_do_zřícení:opt<int>`. Pair with [[Board.nextRingToFall]] to highlight the ring.

## See also
- [[RoundState]]
