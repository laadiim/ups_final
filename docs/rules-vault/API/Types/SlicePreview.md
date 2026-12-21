---
tags:
  - rules/api
  - rules/struct
---

# SlicePreview

```cpp
struct SlicePreview { Hex at; int wound; int slam; bool fell; Hex enemyEnds; };
```
> `Game::Rules::SlicePreview` · `server/src/rules/Match.hpp`

What a slice onto `at` would do, from [[Combat.previewSlice]]: the wound after defences,
slam damage, whether the enemy falls, and where they end up. Protocol line:
`PREVIEW <at> <wound> <slam> <fell> <enemyEnds>`.
