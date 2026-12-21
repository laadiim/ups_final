---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::resetForRound`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
void resetForRound(Hex start);
```

New round: back to `start`, full health, 0 MP, ability ready, turn count and parity cleared, gaze and sandals cleared (§2.3).

## Notes
Upgrades are kept.

## See also
- [[HeroState]]
- [[MatchState.startRound]]
