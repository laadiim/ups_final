---
tags:
  - rules/function
  - rules/MapGenerator
owner: "[[MapGenerator]]"
kind: "public function"
header: "server/src/rules/MapGenerator.hpp"
---

# `MapGenerator::attempt`

> Part of [[MapGenerator]] · public function · `server/src/rules/MapGenerator.hpp` · `server/src/rules/MapGenerator.cpp`

```cpp
Board attempt(std::uint64_t seed, const RulesConfig &rules);
```

One generation pass without validation: boulder, scree and chasm clumps by random walks, one shrine, then mirror.

## See also
- [[MapGenerator]]
