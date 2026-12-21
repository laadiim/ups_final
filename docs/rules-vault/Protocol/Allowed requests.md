---
tags:
  - protocol/reference
---

# Allowed requests

Which client requests are legal in which state ([[Client game states]]). Anything else is
`ERROR BAD_STATE`; an unknown command is `ERROR UNKNOWN_COMMAND`. Spec §5.6.

| State | Allowed requests |
|---|---|
| Connected (before `HELLO`) | `HELLO` — anything else is an immediate `BYE PROTOCOL`, no strikes |
| Lobby | `LIST`, `CREATE`, `JOIN`, `QUIT`, `PONG` |
| Room (waiting) | `LEAVE`, `QUIT`, `PONG` |
| Hero select | `PICK`, `LEAVE`, `QUIT`, `PONG` |
| Round | `STEP`, `PHASE`, `ABILITY`, `END_TURN`, `TAKE`, `LEAVE`, `QUIT`, `PONG` |
| Between rounds | `TAKE`, `LEAVE`, `QUIT`, `PONG` |
| Paused | as in the current phase; `PICK`, `STEP`, `PHASE`, `ABILITY`, `END_TURN` and `TAKE` get `FAIL PAUSED` |

Where it is checked on the server:
- `Lobby::handle` — lobby commands vs. being in a room, `LEAVE` without a room, match
  actions outside a full room.
- `Room::act` — pause (`FAIL PAUSED`), stale `v` (`FAIL STALE`).
- [[Match.apply]] — wrong phase, not your turn, rule violations → [[Error mapping]].
