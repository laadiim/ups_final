---
tags:
  - protocol/reference
---

# Protocol messages

Every message, with the spec section (`shared/protocol.md`) that defines its fields and
limits. Types: `int`, `bool` (`0`/`1`), `opt<T>` (`-` = none), `hex` (`q,r`),
`list<T>` (`;`-separated, `-` = empty), `id` (`[a-z0-9_]{1,32}`), `nick`
(`[A-Za-z0-9_-]{1,16}`), `seat` (`0`/`1`), `v` (int ≥ 0). See [[Coordinates]] for hexes.

## Client → server

| Message | Allowed in ([[Allowed requests]]) | Success reply | Meaning |
|---|---|---|---|
| `HELLO <version> <data_hash> <nick>` | first message only | `WELCOME` | log in or resume (§4.1) |
| `PONG` | any time after `HELLO` | — | answer to `PING` (§4.2) |
| `LIST` | lobby | `ROOMS` | list rooms (§6) |
| `CREATE` | lobby | `JOINED <id> 0` | create a room (§6) |
| `JOIN <room_id>` | lobby | `JOINED <id> 1` | join a waiting room (§6) |
| `LEAVE` | room, game | `LEFT` | leave; during a game it is a forfeit (§6) |
| `QUIT` | any time after `HELLO` | `BYE QUIT` | leave the server; forfeit in a game (§4.5) |
| `LOCAL` | lobby, `--local` only | `JOINED <id> 0` | hot-seat game (§7) — **not implemented** |
| `PICK <v> <hero_id>` | hero select, your pick | `OK` | pick a hero (§8) → [[Pick]] |
| `STEP <v> <hex>` | round, your turn | `OK` | step, maybe slice (§9.4) → [[Step]] |
| `PHASE <v> <hex>` | round, your turn | `OK` | Perseus phases a boulder (§9.4) → [[Phase]] |
| `ABILITY <v> <hex>` | round, your turn | `OK` | use the ability (§9.4) → [[UseAbility]] |
| `END_TURN <v>` | round, your turn | `OK` | end the turn (§9.4) → [[EndTurn]] |
| `TAKE <offer_id> <upgrade_id>` | open offer | `OK` | take an upgrade (§10) → [[Take]] |

Refusals: `FAIL` / `ERROR` codes in [[Error mapping]] and spec §12.3.

## Server → client

| Message | To | Meaning |
|---|---|---|
| `WELCOME lobby` / `WELCOME game <room_id> <seat>` | player | login accepted; `game` = resuming (§4.1, §4.4) |
| `BYE <reason>` | player | connection closing: `QUIT`, `PROTOCOL`, `TIMEOUT`, `REPLACED`, `SHUTDOWN` |
| `PING` | player | keep-alive (§4.2) |
| `ROOMS <list<room>>` | player | room = `<id>,<players>,waiting\|playing,<creator>`; waiting rooms first, rooms that do not fit in 1024 B are left out (§6) |
| `JOINED <room_id> <seat>`, `LEFT` | player | entered / left a room (§6) |
| `OPPONENT_JOINED <nick>` | creator | the room filled up (§6) |
| `PLAYER <seat> <nick> online\|offline` | both | players in the room (§8, also in SNAPSHOT) |
| `PICK_TURN <v> <seat> <list<hero_id>>` | both | who picks, from what (§8) — [[Match.heroesOffered]] |
| `HERO_PICKED <seat> <hero_id>` | both | a hero was picked (§8) |
| `ROUND_START <round> <seat>` | both | round begins, `seat` moves first (§9.1) |
| block `SNAPSHOT` | both | full state (§9.1) — [[Building SNAPSHOT]] |
| block `EVENTS` | both | changes in order (§9.2) — [[Translating events]] |
| block `OPTIONS` | seat to act | legal moves (§9.3) — [[Building OPTIONS]] |
| `OFFER <offer_id> <picks> <reason> <list<upgrade_id>>` | owner | upgrade offer (§10) — [[Match.openOffers]] |
| `OPPONENT_CHOOSING <seat>` | opponent | the other seat is choosing (§10) |
| `UPGRADE_TAKEN <seat> <upgrade_id>` | both | upgrade taken (§10) |
| `ROUND_RESULT <winner:opt<seat>> <reason> <wins_0> <wins_1>` | both | round over (§11) |
| `MATCH_ENDED <winner> <wins_0> <wins_1> rounds\|forfeit` | both | match over, both in lobby (§11) |
| `OPPONENT_STATUS <seat> offline <seconds>` / `online` / `gone` | opponent | opponent's outage (§4.3) |

Not a network message: with `--local` the server prints `PORT <n>` on stdout (§7).
