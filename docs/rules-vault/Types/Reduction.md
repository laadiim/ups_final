---
tags:
  - rules/struct
---

# Reduction

```cpp
struct Reduction { int amount; int floor; };
```
> `Game::Rules::Reduction` · `server/src/rules/HeroState.hpp`

A flat damage reduction with its own floor (§13.3, step 5): `total = max(floor, total - amount)`.
Aegis and Nemean Hide each add `{1, 1}`. Listed by [[HeroState.reductions]], applied in
[[Combat.resolve]] (see [[Damage pipeline]]).
