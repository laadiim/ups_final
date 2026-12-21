---
tags:
  - rules/function
  - rules/Movement
owner: "[[Movement]]"
kind: "public function"
header: "server/src/rules/Movement.hpp"
---

# `Movement::legalSteps`

> Part of [[Movement]] · public function · `server/src/rules/Movement.hpp` · `server/src/rules/Movement.cpp`

```cpp
std::vector<Hex> legalSteps(const RoundState &round, const HeroState &hero);
```

Every hex the hero may step to now. OPTIONS `STEPS`.

## See also
- [[Movement]]
