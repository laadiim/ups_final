---
tags:
  - rules/api
  - rules/type
---

# EndTurn

```cpp
struct EndTurn {};
```
> `Game::Rules::EndTurn` · alternative of [[Action]] · `server/src/rules/Match.hpp`

End the turn. Also resolves the collapse, the deadline and the next turn's start. See [[RoundState.endTurn]].
