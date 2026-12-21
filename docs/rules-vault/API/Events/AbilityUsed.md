---
tags:
  - rules/api
  - rules/event
---

# AbilityUsed

```cpp
struct AbilityUsed { int hero; std::string_view abilityId; Hex target; };
```
> `Game::Rules::AbilityUsed` · alternative of [[Events|Event]] · `server/src/rules/Event.hpp` · inside an EVENTS block

An ability was used; its effects follow. `abilityId` points at a literal.

**Protocol:** `EV ability <seat> <ability_id> <target>`

**Emitted by:** [[RoundState.useAbility]]
