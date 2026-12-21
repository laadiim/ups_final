---
tags:
  - rules/api
  - rules/type
---

# UseAbility

```cpp
struct UseAbility { Hex target; };
```
> `Game::Rules::UseAbility` · alternative of [[Action]] · `server/src/rules/Match.hpp`

Use the active hero's ability on `target`. See [[RoundState.useAbility]] and the hero's [[Ability]].
