---
tags:
  - rules/struct
cpp: "Game::Rules::Result"
header: "server/src/rules/Match.hpp"
---

# Result

> `Game::Rules::Result` · struct · `server/src/rules/Match.hpp`

**What Match::apply and Match::forfeit return.**

## Fields
| Field | Type | Meaning |
|---|---|---|
| `error` | `Error` | [[Error]], `None` on success |
| `events` | `std::vector<Event>` | what happened, in order; empty on refusal ([[Events]]) |

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[Result.ok\|ok]] | public | `error == Error::None`. |
