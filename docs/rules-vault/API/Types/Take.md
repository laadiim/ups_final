---
tags:
  - rules/api
  - rules/type
---

# Take

```cpp
struct Take { int offerId;
  UpgradeId upgrade; };
```
> `Game::Rules::Take` · alternative of [[Action]] · `server/src/rules/Match.hpp`

Take one upgrade from an open offer. Parse the key with [[UpgradeCatalog.findUpgrade]]. See [[Match.take]].
