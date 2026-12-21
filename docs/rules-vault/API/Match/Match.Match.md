---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "constructor"
header: "server/src/rules/Match.hpp"
---

# `Match::Match`

> Part of [[Match]] · constructor · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
explicit Match(std::uint64_t seed, const RulesConfig &rules = RulesConfig{});
```

Creates a match in `HeroSelect`, seat 0 to pick.

## Parameters
| Name | Meaning |
|---|---|
| `seed` | all randomness (maps, offers) is derived from it; log it to replay a match |
| `rules` | tuning, copied; `RulesConfig{}` is the GDD default |

## See also
- [[Match]]
- [[Determinism]]
