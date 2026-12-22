---
tags:
  - client/home
---

# Client

The networked Godot 4.8 / C# client in `client/` (`Agon.csproj`, namespaces `Agon.Net` and
`Agon.Ui`). It reuses the board drawing, hero tokens and screens of the local-only game
[agon-client](https://github.com/laadiim/agon-client), but **computes no rules**: it shows
what the server sent and offers only the moves listed in `OPTIONS`. Czech version:
`client/README.md`.

## Notes
- [[Connection]] — one TCP connection: reader and writer threads, line framing
- [[Session]] — the client state machine: handshake, requests and replies, lobby, game,
  ping, silence, reconnect
- [[GameModel]] — game state built from `SNAPSHOT` / `EVENTS` / `OPTIONS`, with every
  field checked
- [[Client UI]] — Godot screens and what is always on screen
- [[Client testing]] — unit and fake-server tests, bots, GUI runs with outages
- State machines it implements: [[Client connection states]] · [[Client game states]] ·
  [[Turn states]]

## Layers

```
client/src/Net/   no Godot types; compiled into client/tests/ too
  Hex.cs          axial hex, board order of the terrain string
  Fields.cs       field parsers per protocol type (§2), throw ProtocolException
  LineFramer.cs   bytes → lines: 1024 B limit, printable ASCII only
  Blocks.cs       Message (command + fields), BlockAssembler (SNAPSHOT/EVENTS/OPTIONS)
  Connection.cs   one TCP connection, two threads, events into a queue
  GameModel.cs    state of one game
  Session.cs      everything else the UI needs
  Catalog.cs      English names and texts of heroes and upgrades, a few rule constants
client/src/Ui/    Godot nodes: App, ConnectScreen, LobbyScreen, GameScreen (BoardView,
                  HeroToken, Hud, HeroPick, MatchResultView), StatusOverlay, HowToPlay,
                  Autoplay, CommandLine
client/tests/     console app: 18 tests + `bot <port> <n>` (two Sessions play real matches)
```

## Threads

```mermaid
graph LR
  subgraph Connection
    R[reader thread<br/>connect, receive, LineFramer] -->|NetConnected / NetLine /<br/>NetInvalid / NetClosed| Q[(ConcurrentQueue)]
    W[writer thread] -->|socket| S((server))
    S -->|socket| R
  end
  Q -->|Session.Poll every frame| M[Godot main thread<br/>Session, GameModel, UI]
  M -->|Send → BlockingCollection| W
```

- The UI runs in Godot's main thread and calls `Session.Poll()` every frame. `Poll`
  drains the queue and checks timers; it never blocks, so the UI never freezes, even
  while connecting or during an outage.
- Threads share only the event queue, the writer's `BlockingCollection` and, inside
  `Connection`, the socket and a closed flag under one small lock (so `Close` from the
  main thread is safe). `Session` and `GameModel` are touched by the main thread only.
- Every connection attempt is a **new** `Connection` object. Events carry their source,
  and `Poll` drops events from any connection other than the current one, so a late
  event from a dead attempt cannot confuse the new one.

## Rules the client follows

- **No rules code.** Legal steps, slices with damage previews, Perseus's phases and
  ability targets come from `OPTIONS` ([[Building OPTIONS]]). The client highlights
  exactly those and sends nothing else.
- **No networking or serialization libraries:** `System.Net.Sockets` only (not Godot's
  `StreamPeerTCP` or ENet), messages parsed by hand, no JSON.
- **Everything from the server is checked**, both format and whether it makes sense now
  (see [[GameModel]] and [[Session]]). Invalid data closes the connection with
  "The server sent invalid data." and does **not** reconnect (spec §12.2).
- **Display-only constants.** Between snapshots the client counts a few things down
  itself, for display only: the ability cooldown (from the hero's cooldown in the last
  SNAPSHOT) and the turns until the next ring collapses. The latter uses the collapse
  constants in `Catalog` (first collapse on turn 18, then every 2 turns, 3 rings, deadline
  turn 24), which duplicate `RulesConfig` on the server; they should move to
  `shared/data` ([[Known gaps]]). The next `SNAPSHOT` overrides both.

## Build and run

```bash
cd client && make && make test                      # dotnet build, network-layer tests
cd client && make bots PORT=4242 MATCHES=3          # two Sessions play real matches
godot --path client -- --host 10.0.0.5 --nick a --connect
godot --path client -- --nick a --autoplay --create --screenshots /tmp/shots
```

Needs the .NET 10 SDK and the Godot .NET editor matching `Godot.NET.Sdk` in `Agon.csproj`
(4.8 now). `make export-linux` / `make export-windows` need Godot's export templates.
The log is `agon-client.log` in Godot's user directory
(`~/.local/share/godot/app_userdata/Agon/`, on Windows `%APPDATA%\Godot\app_userdata\Agon\`).
