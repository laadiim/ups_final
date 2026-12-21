---
tags:
  - rules/struct
cpp: "Game::Rules::Combat::DamageOutcome"
header: "server/src/rules/Combat.hpp"
---

# DamageOutcome

> `Game::Rules::Combat::DamageOutcome` · struct · `server/src/rules/Combat.hpp`

**The full result of one hit, computed without changing anything; also the slice preview.**

## Fields
| Field | Type | Meaning |
|---|---|---|
| `raw` | `int` | damage of the source |
| `pushHexes` | `int` | hexes actually travelled |
| `slam` | `int` | damage from the untravelled part of the push (0 after a fall) |
| `fell` | `bool` | pushed into a chasm |
| `wound` | `int` | health actually lost, after defences |
| `finalHex` | `Hex` | where the target ends up |

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[DamageOutcome.gross\|gross]] | public | Damage before defences: `raw + slam`. |
