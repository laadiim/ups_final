---
tags:
  - rules/api
  - rules/enum
---

# MatchPhase

```cpp
enum class MatchPhase : std::uint8_t { HeroSelect, Playing, Upgrades, Over };
```
> `Game::Rules::MatchPhase` · `server/src/rules/Match.hpp`

| Value | Meaning | SNAPSHOT `fáze` |
|---|---|---|
| `HeroSelect` | seats pick, seat 0 first | `select` |
| `Playing` | a round is being fought (a shrine offer may be open) | `playing` |
| `Upgrades` | between rounds, both seats take their offers concurrently | `upgrades` |
| `Over` | match finished | `over` |

Returned by [[Match.phase]]. Diagram in [[Match]].
