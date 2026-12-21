---
tags:
  - rules/method
  - rules/RoundState
owner: "[[RoundState]]"
kind: "private"
header: "server/src/rules/RoundState.hpp"
---

# `RoundState::tryClaimShrine`

> Part of [[RoundState]] · private · `server/src/rules/RoundState.hpp` · `server/src/rules/RoundState.cpp`

```cpp
void tryClaimShrine(HeroState &hero, std::vector<Event> &events);
```

Claims the unclaimed shrine the hero stands on, if it is in the **opponent's** half (§10.3).

## Events appended
`ShrineClaimed`.

## Notes
Only checked at the start of the hero's turn, not when stepping onto it.

## See also
- [[RoundState]]
