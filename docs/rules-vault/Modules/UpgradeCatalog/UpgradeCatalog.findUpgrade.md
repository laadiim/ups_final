---
tags:
  - rules/function
  - rules/UpgradeCatalog
owner: "[[UpgradeCatalog]]"
kind: "public function"
header: "server/src/rules/Upgrades.hpp"
---

# `Game::Rules::findUpgrade`

> Part of [[UpgradeCatalog]] · public function · `server/src/rules/Upgrades.hpp` · `server/src/rules/Upgrades.cpp`

```cpp
std::optional<UpgradeId> findUpgrade(std::string_view key);
```

Looks an upgrade up by protocol key (e.g. `"sure_footed"`).

## Returns
Empty for an unknown key → `ERROR INVALID_VALUE`.

## See also
- [[UpgradeCatalog]]
- [[Parsing network input]]
