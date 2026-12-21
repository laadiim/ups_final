---
tags:
  - rules/function
  - rules/HeroCatalog
owner: "[[HeroCatalog]]"
kind: "public function"
header: "server/src/rules/Heroes.hpp"
---

# `Game::Rules::findHero`

> Part of [[HeroCatalog]] · public function · `server/src/rules/Heroes.hpp` · `server/src/rules/Heroes.cpp`

```cpp
std::optional<HeroId> findHero(std::string_view key);
```

Looks a hero up by protocol key (e.g. `"achilles"`).

## Returns
Empty for an unknown key → reply `ERROR INVALID_VALUE`. A known but unplayable hero parses fine and is then refused by [[Match.apply]] with `HeroUnavailable`.

## See also
- [[HeroCatalog]]
- [[Parsing network input]]
