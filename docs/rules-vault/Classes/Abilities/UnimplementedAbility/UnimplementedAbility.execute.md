---
tags:
  - rules/method
  - rules/UnimplementedAbility
owner: "[[UnimplementedAbility]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `UnimplementedAbility::execute`

> Part of [[UnimplementedAbility]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/Registry.cpp`

```cpp
void execute(RoundState &round, HeroState &hero, Hex target, std::vector<Event> &events) const override;
```

Unreachable through the rules (they check `canUse` and `targets` first). A silent no-op would hide the bug, so it throws.

## See also
- [[UnimplementedAbility]]
