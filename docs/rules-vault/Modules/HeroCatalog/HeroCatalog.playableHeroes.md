---
tags:
  - rules/function
  - rules/HeroCatalog
owner: "[[HeroCatalog]]"
kind: "public function"
header: "server/src/rules/Heroes.hpp"
---

# `Game::Rules::playableHeroes`

> Part of [[HeroCatalog]] · public function · `server/src/rules/Heroes.hpp` · `server/src/rules/Heroes.cpp`

```cpp
std::vector<HeroId> playableHeroes();
```

Heroes with `playable() == true`, in roster order.

## Notes
[[Match.heroesOffered]] builds the PICK_TURN list from this, minus the other seat's pick.

## See also
- [[HeroCatalog]]
