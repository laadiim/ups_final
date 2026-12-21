---
tags:
  - rules/api
  - rules/type
---

# Action

```cpp
using Action = std::variant<Pick, Step, Phase, UseAbility, EndTurn, Take>;
```
> `Game::Rules::Action` · `server/src/rules/Match.hpp`

One player request, passed to [[Match.apply]] with the seat that sent it.

| Action | Protocol | Allowed in |
|---|---|---|
| [[Pick]] | `PICK <v> <hero_id>` | `HeroSelect`, the picking seat |
| [[Step]] | `STEP <v> <hex>` | `Playing`, active seat, no open offer |
| [[Phase]] | `PHASE <v> <hex>` | same |
| [[UseAbility]] | `ABILITY <v> <hex>` | same |
| [[EndTurn]] | `END_TURN <v>` | same |
| [[Take]] | `TAKE <offer_id> <upgrade_id>` | `Playing` (shrine) or `Upgrades`, offer owner |

Build it only from fully parsed and range-checked fields ([[Parsing network input]]).
