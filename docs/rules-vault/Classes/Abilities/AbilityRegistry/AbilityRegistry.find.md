---
tags:
  - rules/function
  - rules/AbilityRegistry
owner: "[[AbilityRegistry]]"
kind: "internal (anonymous namespace)"
header: "server/src/rules/abilities/Ability.hpp"
---

# `Game::Rules::find`

> Part of [[AbilityRegistry]] · internal (anonymous namespace) · `server/src/rules/abilities/Ability.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
const Ability *find(std::string_view id);
```

Linear lookup over the four registered abilities.

## See also
- [[AbilityRegistry]]
