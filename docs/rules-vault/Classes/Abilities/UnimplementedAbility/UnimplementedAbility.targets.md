---
tags:
  - rules/method
  - rules/UnimplementedAbility
owner: "[[UnimplementedAbility]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `UnimplementedAbility::targets`

> Part of [[UnimplementedAbility]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
std::vector<Hex> targets(const RoundState &round, const HeroState &hero) const override;
```

Always empty.

## See also
- [[UnimplementedAbility]]
