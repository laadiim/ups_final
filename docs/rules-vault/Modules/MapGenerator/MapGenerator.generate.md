---
tags:
  - rules/function
  - rules/MapGenerator
owner: "[[MapGenerator]]"
kind: "public function"
header: "server/src/rules/MapGenerator.hpp"
---

# `MapGenerator::generate`

> Part of [[MapGenerator]] · public function · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

```cpp
Result generate(std::uint64_t seed, const RulesConfig &rules = RulesConfig{});
```

A validated, half-turn symmetric board. Retries with `seed + 1, + 2, …`, falls back to [[MapGenerator.fallback]] after `maxAttempts` (§5.6).

## Returns
[[MapGenerator.Result]]. Always returns a board; never loops forever.

## See also
- [[MapGenerator]]
