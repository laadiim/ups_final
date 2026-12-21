---
tags:
  - rules/function
  - rules/UpgradeCatalog
owner: "[[UpgradeCatalog]]"
kind: "public function"
header: "server/src/rules/Upgrades.hpp"
---

# `Game::Rules::upgradeDefinition`

> Part of [[UpgradeCatalog]] · public function · `server/src/rules/Upgrades.hpp` · `server/src/rules/Upgrades.cpp`

```cpp
const UpgradeDefinition &upgradeDefinition(UpgradeId id);
```

The definition of one upgrade.

## Throws
`std::out_of_range` for an invalid enumerator. Parse with [[UpgradeCatalog.findUpgrade]].

## See also
- [[UpgradeCatalog]]
