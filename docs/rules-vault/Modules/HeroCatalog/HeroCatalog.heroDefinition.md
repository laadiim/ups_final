---
tags:
  - rules/function
  - rules/HeroCatalog
owner: "[[HeroCatalog]]"
kind: "public function"
header: "server/src/rules/Heroes.hpp"
---

# `Game::Rules::heroDefinition`

> Part of [[HeroCatalog]] · public function · `server/src/rules/Heroes.hpp` · `server/src/rules/Heroes.cpp`

```cpp
const HeroDefinition &heroDefinition(HeroId id);
```

The definition of one hero.

## Throws
`std::out_of_range` if `id` is not a valid enumerator (e.g. an int cast from the network). Parse with [[HeroCatalog.findHero]] instead.

## See also
- [[HeroCatalog]]
