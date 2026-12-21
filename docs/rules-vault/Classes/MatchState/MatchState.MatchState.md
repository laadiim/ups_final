---
tags:
  - rules/method
  - rules/MatchState
owner: "[[MatchState]]"
kind: "constructor"
header: "server/src/rules/MatchState.hpp"
---

# `MatchState::MatchState`

> Part of [[MatchState]] · constructor · `server/src/rules/MatchState.hpp` · `server/src/rules/MatchState.cpp`

```cpp
MatchState(const HeroDefinition &first, const HeroDefinition &second, std::uint64_t seed, const RulesConfig &rules = RulesConfig{});
```

Creates seat 0 with `first` at `startA()` and seat 1 with `second` at `startB()`. Seat 0 has the initiative for round 1 (§2.2).

## See also
- [[MatchState]]
