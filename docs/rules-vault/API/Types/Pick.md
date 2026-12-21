---
tags:
  - rules/api
  - rules/type
---

# Pick

```cpp
struct Pick { HeroId hero; };
```
> `Game::Rules::Pick` · alternative of [[Action]] · `server/src/rules/Match.hpp`

Hero select (protocol §8). Parse the key with [[HeroCatalog.findHero]].
