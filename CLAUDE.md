# CLAUDE.md

## What this is

Semester project for **KIV/UPS** (Computer Networks, ZČU): a networked multiplayer game with
a client–server architecture (1 server : N clients). The game is **Agon**, a turn-based
two-player hex-board duel with Greek heroes, which already exists as a local-only Godot/C#
game in `agon-client` (github.com/laadiim/agon-client).

The goal is to turn it into an online game:

- **Server** (`server/`, C++): the authoritative rules engine. It validates every move,
  resolves it and broadcasts the result. It runs a lobby with rooms, many games at once.
- **Client** (`client/`, Godot 4 / C#): a thin client. It renders state, sends what the
  player wants to do, and only offers moves the server listed as legal. It does **not**
  compute rules.
- **Shared** (`shared/`): the protocol spec and the hero/ability/upgrade/rules data both
  sides load. No shared *code*, because the two sides are written in different languages.

Local (hot-seat) multiplayer is kept by having the client start the server itself
(`agon-server --local --port 0`). It isn't required by the assignment, so it comes last.

## Repository layout

```
CLAUDE.md, README.md
notes/            personal notes (notes/protocol.md is an old English draft, superseded)
shared/
  protocol.md     THE protocol spec (Czech), the contract both sides are built against
  data/           shared game data (format not decided yet: XML or a hand-parsed line format)
server/           C++20, CMake + Makefile wrapper
  src/main.cpp    agon-server entry point: config, signals, Lobby + Server
  src/config/     command-line and config-file options (protocol §14)
  src/log/        logging
  src/net/        listening socket, connections, line framing, poll() loop, ping/timeouts
  src/protocol/   parsing and formatting messages, field validation, error codes
  src/session/    players by nickname, strikes (FAIL/ERROR replies)
  src/lobby/      Lobby (players, rooms, limits, dispatch by state) and Room (one match,
                  version v, pause/forfeit on outage, events → protocol lines)
  src/rules/      game rules, no sockets (library agon_rules), ported from Agon.Core
  src/cli/        agon-cli: hot-seat text UI over the rules, no network
  tests/          framework-free tests (tests/main.cpp); LobbyTests drive Lobby without sockets
  tools/          dev scripts: play_match.py (two bots play whole matches over TCP),
                  robustness.py (invalid input and outage scenarios over TCP)
docs/rules-vault/ Obsidian vault (English): agon_rules API, protocol digest and state
                  machines (Protocol/), server testing (Protocol/Server testing.md),
                  the client (Client/: Session, GameModel, UI, Client testing.md)
client/           Godot 4.8 / C# thin client (Agon.csproj, make), ported from agon-client
  src/Net/        protocol, framing, GameModel, Session (state machine, reconnect);
                  no Godot types, compiled into tests/ too
  src/Ui/         Godot screens: App, ConnectScreen, LobbyScreen, GameScreen, BoardView,
                  Hud, HeroToken, StatusOverlay, Autoplay (--autoplay dev mode)
  tests/          console app: unit + fake-server tests; `bot <port> <n>` plays real matches
```

CMake targets: `agon_rules` (rules), `agon_core` (everything else but `main.cpp`),
`agon-server`, `agon-cli`, `agon-tests`.

The client used to be planned as the agon-client submodule; it now lives here as plain
files (agon-client stays the local-only game).

`server/` and `shared/` are plain directories for now. The plan is to split them into
their own repos (`agon-server`, `agon-shared`) and use submodules, with `shared` included
in both client and server. Don't create remote repos or submodules without asking.

## Build and test

```bash
cd server && make            # Debug build into server/build/
cd server && make test       # run tests (ctest)
cd server && make release    # Release build into server/build-release/
cd server && make asan       # AddressSanitizer + UBSan build into server/build-asan/
python3 server/tools/robustness.py server/build/agon-server [--long] [-k name]
./server/build/agon-server --port 4242 --max-rooms 16 --max-players 64
./server/build/agon-cli --seed 7                  # play the rules locally, no network
python3 server/tools/play_match.py 4242 1         # two bots play one match over TCP
cd client && make && make test                    # build client, network-layer tests
cd client && make bots PORT=4242 MATCHES=3        # two C# Sessions play real matches
godot --path client -- --nick a --connect         # run the GUI (Godot .NET 4.8 editor binary)
godot --path client -- --nick a --autoplay --create --screenshots /tmp/shots
```

Handshake for manual testing with `nc`: `HELLO 1 0000000000000000 <nick>` (protocol
version, data hash, nick, in that order).

The assignment requires building with a standard tool (make/cmake, dotnet). Bash build
scripts and IDE-only builds don't count. Keep `make` working from a clean checkout on
plain Linux.

## Hard requirements from the assignment

Breaking a "red" requirement means the work is rejected. Check changes against these.

- **No libraries for networking or message serialization.** The server uses raw BSD
  sockets only. The client uses only the language's standard library:
  `System.Net.Sockets`, **not** Godot's `StreamPeerTCP`/`ENet`, and no JSON libraries
  for messages. Messages are parsed by hand. C++ networking TS is also banned.
- **Text protocol over TCP**, unencrypted. Nothing is sent when idle except an
  occasional ping. Every request gets a reply.
- **Both apps must be stable:** no crashes, no unhandled exceptions, no deadlocks,
  runnable for several games in a row without a restart.
- **Both apps must handle invalid input from the other side:** random bytes
  (`cat /dev/urandom | nc …`), well-formed messages with nonsense values, messages in the
  wrong state, and moves that break the game rules. The other side gets disconnected (the
  protocol allows up to 3 strikes).
- **Recovery after outages:** a killed client, short network loss and long network loss.
  Short outages reconnect automatically, with no user action. Long outages remove the
  player and send the opponent back to the lobby. Both players must be told about the
  opponent's outage.
- **Lobby with rooms.** After a game, players go back to the lobby.
- **Server:** parallel independent rooms. Configurable bind IP/port (not hardcoded),
  room limit and player limit.
- **Client:** GUI (not a console). Lets the user enter server address and port. The UI
  never freezes waiting on the network. Players are identified by nickname, and nickname
  collisions are not handled. All user input is validated. The client always shows the
  board, the nicknames, whose turn it is, and when the server or the opponent is
  unreachable.
- **Demo setup:** server on Linux, clients on Linux **and Windows** (lab UC-326).
- **Documentation (Czech):** game description, the protocol in enough detail to implement
  an alternative client or server (formats, types, value limits, state diagram, errors),
  the architecture of both apps, the parallelization method, build and run steps.

## Design decisions (already made; don't relitigate without reason)

- **Single-threaded server with a `poll()` event loop.** Non-blocking sockets, a
  per-connection input buffer split into lines. Rooms are plain objects the loop
  dispatches to, so there are no locks.
- **Server is authoritative; client is thin.** The server sends `OPTIONS` (legal steps,
  slices with damage previews, ability targets) and the client highlights exactly those.
- **State versions (`v`):** every block from the server carries a version, and actions
  quote it. A stale action gets `FAIL STALE` (no strike), which absorbs double clicks.
- **`FAIL` vs `ERROR`:** `FAIL` is a legitimate refusal and is not penalised. `ERROR` is
  an invalid message, including moves that break the rules, and counts as a strike.
  Three strikes → `BYE PROTOCOL`. Anything other than a valid `HELLO` as the first
  message → immediate disconnect.
- **Identity is the nickname.** A `HELLO` with an existing nickname takes over that
  session. That's how resume works, including after the client is killed.
- **Outages:** a 60 s grace period during which the game is paused. After that, forfeit,
  and the room closes.
- **Randomness:** only the server rolls (map generation, upgrade draws) and sends the
  results. No PRNG has to match across languages.
- **Data hash:** the handshake carries an FNV-1a 64-bit hash of the shared data files, so
  mismatched builds are refused. Not implemented yet: `shared/data` is still empty and the
  server expects `0000000000000000` (TODO in `server/src/main.cpp`).

`shared/protocol.md` is the source of truth for anything on the wire. If code and
protocol disagree, fix one of them deliberately and keep the other in sync. Don't let
them drift.

## Porting the rules

The reference implementation is the C# library `core/` in agon-client
(`/home/laadim/Projects/agon-client/core`, about 2,500 lines): `Hex`, `Terrain`, `Board`,
`LineOfSight`, `Movement`, `HeroState`, `Combat`, `Abilities/*`, `RoundState`,
`MapGenerator`, `MatchState`, `GameEvent`. The game design doc is
`agon-client/agongdd.typ`.

- Port file by file, in dependency order: Hex → Terrain/Board → LineOfSight → Movement →
  HeroState → Combat → abilities → RoundState → MapGenerator → MatchState.
- Port the existing C# tests (`agon-client/tests`) along with the code. Planned: a C#
  recorder that plays seeded matches and dumps actions plus expected events and state, for
  the C++ tests to replay.
- Prefer integer math. The C# code uses `double` in `Hex.Line`/`LineOfSight` (with
  epsilon nudges) and in `HeroState.DamageMultiplier`.
- Replace `System.Random` with a small PRNG of our own. It doesn't need to match C#.
- Keep `agon_rules` free of sockets and I/O so it stays testable.

## Plan and milestones

Course bonus checkpoints: **week 5** protocol description (state diagram + messages),
**week 9** server/client skeleton (connect, list and create rooms), **week 12** handling
of invalid messages and outages. Final submission by the **end of January**.

0. Finish the protocol and the repo setup. **Done.**
1. Server skeleton: `net/` (poll loop, framing), `protocol/`, `session/`, `lobby/`.
   `HELLO`/`PING`/`LIST`/`CREATE`/`JOIN`/`LEAVE`/`QUIT`, strikes. **Server side done.**
   Client `Session`/`Connection` (reader + writer threads → queue drained on the Godot
   main thread), connect and lobby screens: **done.**
2. Port the rules into `src/rules/`. **Done** for Achilles, Heracles, Perseus, Odysseus;
   the other four heroes and the Second Wind/Echo upgrades are not live
   (`docs/rules-vault/API/Known gaps.md`).
3. Network play: rooms run matches. **Server side done and verified:** two scripted
   clients (`server/tools/play_match.py`) play whole matches over TCP with no `ERROR`,
   and several games in a row run on one server. The client renders
   `SNAPSHOT`/`EVENTS`/`OPTIONS`: **done**; GUI clients (`--autoplay`) play whole matches
   in a row, and `make bots` ran 10 matches with no `ERROR`.
4. Outages and invalid input on both sides. **Server side done and verified over real
   sockets:** `server/tools/robustness.py` (22 scenarios: urandom before/after `HELLO`
   and mid-game, nonsense values, wrong state, rule violations, framing, strikes, kill,
   DROP/REJECT via an in-script proxy since iptables needs root, takeover, 60 s forfeit,
   both offline, limits, parallel rooms) all pass, also under `make asan`. 16 bot matches
   on one ASan server: no memory errors or leaks, no fd leak. Valgrind is not installed
   here; ASan/LSan replaces it. Client side: **done and verified with the GUI** via a
   TCP proxy that black-holes traffic (25 s: auto-reconnect and resume; 80 s: opponent gets
   forfeit), kill -9 + restart with the same nick (resume), random bytes from a fake
   server ("The server sent invalid data", no reconnect); fake-server unit tests in
   `client/tests`. Not yet tried on Windows / the lab PCs. ← current
5. Write the docs, verify the build on the lab PCs, then
   local mode if time allows. Local mode (`--local`) is not implemented on the server yet
   (TODO in `Lobby.cpp`); the flag only binds to 127.0.0.1 and prints `PORT <n>`.

Open questions (also protocol §16):
- Turn timer: the game has none, so a player can stall forever.
- Endless draws: an exact HP tie at the deadline replays the round with no limit. Two
  passive players (or bots) can draw dozens of rounds in a row; one bot match drew
  49 rounds. Matches the GDD and the C# reference, so changing it is a design decision.
- Whether a coin flip should decide who picks first instead of the room creator.

## Conventions

- **Language:** code identifiers in English. Comments, logs and documentation in **Czech**
  (the course is Czech). Match the style already in `server/src`. On-screen text in the
  client is in plain **English**: short and factual, no flavour text.
- **Rules code is the exception:** `src/rules/` and `src/cli/` use namespace `Game::Rules`
  / `Game::Cli` and English comments, as ported. Don't mix the styles within a file.
- **C++:** C++20, namespace `agon` (`agon::net`, `agon::lobby`, …), headers `.hpp`, `#pragma once`,
  includes relative to `src/` (`#include "rules/Hex.hpp"`). Must build warning-free with
  `-Wall -Wextra -Wpedantic`. No exceptions escaping into the event loop: a bad message
  from one client must never take the server down.
- **Validation everywhere:** every field received from the network is range-checked
  (hexes on the board, known ids, seat 0/1, int ranges) before use.
- Run the server under `valgrind` now and then (or `make asan` where valgrind is
  missing), and rerun `tools/robustness.py` after server changes. The assignment
  recommends it, and the demo includes a resource-usage check.
- New server source files must be added to `server/CMakeLists.txt` (files are listed
  explicitly, no glob).
