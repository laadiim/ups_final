---
tags:
  - rules/method
  - rules/UnimplementedAbility
owner: "[[UnimplementedAbility]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `UnimplementedAbility::canUse`

> Part of [[UnimplementedAbility]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
bool canUse(const RoundState &round, const HeroState &hero) const override;
```

Always `false`.

## See also
- [[UnimplementedAbility]]
