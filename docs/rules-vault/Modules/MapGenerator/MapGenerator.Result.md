---
tags:
  - rules/struct
cpp: "Game::Rules::MapGenerator::Result"
header: "server/src/rules/MapGenerator.hpp"
---

# MapGenerator.Result

> `Game::Rules::MapGenerator::Result` · struct · `server/src/rules/MapGenerator.hpp`

**What [[MapGenerator.generate]] returns.**

## Fields
| Field | Type | Meaning |
|---|---|---|
| `board` | `Board` | the board |
| `seed` | `std::uint64_t` | the seed that produced it (the input seed for the fallback) |
| `attempts` | `int` | attempts used |
| `usedFallback` | `bool` | the stock board was used |
