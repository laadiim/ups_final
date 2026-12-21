---
tags:
  - rules/method
  - rules/MyrmidonCharge
owner: "[[MyrmidonCharge]]"
kind: "override"
header: "server/src/rules/abilities/Abilities.hpp"
---

# `MyrmidonCharge::execute`

> Part of [[MyrmidonCharge]] · override · `server/src/rules/abilities/Abilities.hpp` · `server/src/rules/abilities/MyrmidonCharge.cpp`

```cpp
void execute(RoundState &round, HeroState &hero, Hex target, std::vector<Event> &events) const override;
```

Direction = last step of the dash line, or straight at the enemy for a zero dash.
If `target + direction` is the enemy: [[Combat.apply]] with `abilityDamage` and
`extraPush = abilityPush - abilityDamage`.

## Events appended
`Stepped` with cost 0 (if he moved), then the strike's [[Combat.apply]] events.

## See also
- [[MyrmidonCharge]]
