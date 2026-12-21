---
tags:
  - rules/method
  - rules/DamageOutcome
owner: "[[DamageOutcome]]"
kind: "public method"
header: "server/src/rules/Combat.hpp"
---

# `Combat::DamageOutcome::gross`

> Part of [[DamageOutcome]] · public method · `server/src/rules/Combat.hpp`

```cpp
int gross() const;
```

Damage before defences: `raw + slam`.

## Notes
After a fall `slam` is 0, so this does not include the chasm damage despite the header comment.

## See also
- [[DamageOutcome]]
