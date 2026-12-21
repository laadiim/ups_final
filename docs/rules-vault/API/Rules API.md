---
tags:
  - rules/api
  - rules/guide
---

# Rules API

The rules library (`agon_rules`, `server/src/rules/`) is a pure C++20 static library
with **no sockets, no I/O, no threads, no globals that change**. The app talks to it
through one object, [[Match]], and reads state through const pointers it hands out.

```cmake
target_link_libraries(<your target> PRIVATE agon_rules)   # include dirs: server/src
```
```cpp
#include "rules/Match.hpp"          // pulls in everything the API needs
namespace R = Game::Rules;
```

## The whole surface

| You want to… | Call | Gives |
|---|---|---|
| start a match for a room | [[Match.Match]]`(seed)` | match in `HeroSelect` |
| perform a player request | [[Match.apply]]`(seat, action)` | [[Result]] (error or events) |
| end it early (QUIT / LEAVE / outage) | [[Match.forfeit]]`(seat)` | `MatchEnded` |
| know the phase | [[Match.phase]] | [[MatchPhase]] |
| know who acts | [[Match.seatToAct]], [[Match.pickTurn]], [[RoundState.active]] | seat |
| hero select list | [[Match.heroesOffered]] | `PICK_TURN` list |
| legal moves | [[Match.options]]`(seat)` | [[Options]] → OPTIONS |
| open upgrade offers | [[Match.openOffers]]`(seat)` | [[UpgradeOffer]]s |
| score, round number | [[Match.state]] → [[MatchState]] | SNAPSHOT `MATCH` |
| board, heroes, turn, shrines | [[Match.round]] → [[RoundState]], [[Board]], [[HeroState]] | SNAPSHOT |
| final result | [[Match.winner]], [[Match.endReason]] | `MATCH_ENDED` |
| parse ids from text | [[HeroCatalog.findHero]], [[UpgradeCatalog.findUpgrade]] | enum or empty |
| format a hex | [[Hex.toString]] | `q,r` |

Inputs: [[Action]] = [[Pick]] · [[Step]] · [[Phase]] · [[UseAbility]] · [[EndTurn]] · [[Take]].
Outputs: [[Error]] and [[Events]].

## Guides

- [[Integration guide]] — how a room drives a `Match`, end to end, with code
- [[Error mapping]] — `Error` → `OK` / `FAIL` / `ERROR` codes
- [[Translating events]] — `Result::events` → EVENTS blocks and match messages
- [[Building SNAPSHOT]] · [[Building OPTIONS]]
- [[Parsing network input]] — what to validate before building an `Action`
- [[Safety and exceptions]] — what can throw, what cannot
- [[Determinism]] — seeds and replays
- [[Known gaps]] — what is not implemented or needs a decision

## Contract in one paragraph

`apply` is **atomic**: on error nothing changes and `events` is empty; on success the
state has moved on and `events` says how, in order. All queries are const and cheap
enough to call after every action. Pointers/references returned by queries
(`state()`, `round()`, `openOffers()`) stay valid until the next `apply`/`forfeit` on the
same `Match` — re-fetch them after each call.
