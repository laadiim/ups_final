---
tags:
  - rules/method
  - rules/Match
owner: "[[Match]]"
kind: "public method"
header: "server/src/rules/Match.hpp"
---

# `Match::heroesOffered`

> Part of [[Match]] · public method · `server/src/rules/Match.hpp` · `server/src/rules/Match.cpp`

```cpp
std::vector<HeroId> heroesOffered() const;
```

Heroes the picking seat may choose: playable heroes minus the one the other seat took (no mirror matches).

## Returns
Empty outside `HeroSelect`. PICK_TURN `<list<hero_id>>`.

## See also
- [[Match]]
