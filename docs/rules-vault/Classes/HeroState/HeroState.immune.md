---
tags:
  - rules/method
  - rules/HeroState
owner: "[[HeroState]]"
kind: "public method"
header: "server/src/rules/HeroState.hpp"
---

# `HeroState::immune`

> Part of [[HeroState]] · public method · `server/src/rules/HeroState.hpp` · `server/src/rules/HeroState.cpp`

```cpp
bool immune() const;
```

Step 7 of the damage pipeline: true in Ichor (wound becomes 0). Pushes are unaffected (R4).

## See also
- [[HeroState]]
- [[Damage pipeline]]
