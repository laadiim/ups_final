---
tags:
  - rules/api
  - rules/guide
---

# Known gaps

Things to know before building on the API, as of the current `server/src/rules`.

## Not implemented
- Heroes **Atalanta, Ajax, Theseus, Orpheus** are not playable (`abilityLive` /
  `passiveLive` false); [[Match.heroesOffered]] leaves them out. Their signatures are
  not live either.
- Upgrades **Second Wind** and **Echo** are not live and never offered.
- No ability creates [[Marker]]s yet, so `MARKER` lines are always absent.
- Falling heroes land on a deterministic nearest hex; the GDD's choice among equal
  hexes is not offered ([[Board.nearestFreeHex]]).
- [[Board.blockingNeighbours]] and [[LineOfSight.rayCast]] exist but nothing uses them yet.

## Network-layer decisions (now settled in `server/src/lobby/`)
- **Turn timer:** still none. A player can stall forever (open question, protocol §16).
- **Endless draws:** an exact HP tie at the deadline replays the round, with no limit
  ([[RoundState.resolveDeadline]]). Passive players can draw indefinitely; a bot match
  drew 49 rounds in a row. Same as the GDD and C#; open question, protocol §16.
- **`TAKE` while paused:** decided: `Room::act` answers `FAIL PAUSED` for every match
  action, `TAKE` and `PICK` included.
- **Version `v`:** `Room::version_`, bumped once per successful `apply` or `forfeit`.
- **Off-board hexes:** `Lobby::action` parses hexes with `protocol::parseHex` against the
  board radius, so they become `ERROR INVALID_VALUE` before reaching the rules.

## Not implemented on the server (not required by the assignment)
- **Data hash:** `HELLO` must carry `0000000000000000`; the FNV-1a hash of `shared/data`
  is not computed yet (spec §13, TODO in `server/src/main.cpp`).
- **Local mode:** `--local` binds to 127.0.0.1 and prints `PORT <n>`, nothing more.

Everything the assignment does require of the server is covered by [[Server testing]].

## Client
- **Data duplicated in the client:** hero and upgrade names and texts (English) and the
  ring-collapse constants live in `client/src/Net/Catalog.cs` until `shared/data` has a
  format. If [[RulesConfig]] changes, the collapse countdown in the HUD is wrong until
  the next SNAPSHOT; nothing the client sends depends on it ([[GameModel]]).
- **Data hash:** the client sends `0000000000000000`, the same as the server expects.
- **Local mode:** the client cannot start its own server yet (the server has no `LOCAL`).
- **Not run on Windows or the lab PCs**, and the Godot export is untested here (no export
  templates). See [[Client testing]].

## Doc / code mismatches spotted while writing this
- [[DamageOutcome.gross]]: the comment says "raw plus slam, or raw plus the chasm", but
  after a fall `slam` is 0, so `gross()` returns only `raw`.
- [[RoundState.tryClaimShrine]] runs only at the start of the hero's turn, so a shrine
  is claimed the turn **after** stepping onto it. Matches the protocol text ("na začátku
  svého tahu"), worth knowing for the client UI.

## Edge cases that are handled
- A shrine offer with no choices (Common pool exhausted) has 0 picks: it is never
  announced and never blocks the turn.
- If both round-end offers end up empty, the next round starts at once.
