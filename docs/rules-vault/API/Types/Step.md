---
tags:
  - rules/api
  - rules/type
---

# Step

```cpp
struct Step { Hex to; };
```
> `Game::Rules::Step` · alternative of [[Action]] · `server/src/rules/Match.hpp`

One step, which may be a slice. `to` must be adjacent; see [[RoundState.step]].
