---
tags:
  - client/class
---

# Session

```csharp
public sealed class Session(Func<double>? clock = null)
```
> `Agon.Net.Session` · `client/src/Net/Session.cs` · part of [[Client]]

The client's protocol state machine: login, requests and their replies, lobby, room,
game, ping, silence detection and automatic reconnect. No Godot types; the UI calls
`Poll()` every frame and reads properties. The clock is injectable, so the tests can
run 70 s of reconnecting in milliseconds.

## State

| Property | Values | Machine |
|---|---|---|
| `Link` | `Disconnected`, `Connecting`, `Online`, `Reconnecting` | [[Client connection states]] |
| `Place` | `Lobby`, `Room`, `Game` | [[Client game states]] |
| `Game` | [[GameModel]] of the current game, or null | match phase, opponent online/offline/gone |
| `MatchResult`, `FinishedGame` | result of the last match and its game, until `DismissMatchResult()` | result screen |
| `Rooms`, `RoomId` | last `ROOMS` list, current room | lobby |
| `DisconnectReason` | English text shown on the connect screen; null after `QUIT` | |
| `ReconnectSecondsLeft`, `OpponentDeadline` | countdowns for [[Client UI]] banners | |
| `ActionPending` | an action was sent and has no reply yet | blocks further actions |
| `Notices`, `GameLog` | queues of English messages: toasts, and the game log beside the board | |
| `Revision` | bumped on every change, so the UI knows when to redraw | |

## Timers (spec §4.2, §4.3, §5.5)

| Constant | Value | Meaning |
|---|---|---|
| `SilenceTimeout` | 15 s | no line from the server while `Online` → outage, `Reconnecting` |
| `ReconnectEvery` | 2 s | a new attempt (new [[Connection]], `HELLO` with the same nick) |
| `ReconnectGiveUp` | 70 s | then `Disconnected` with "Lost connection to the server." |
| `ConnectTimeout` + `HelloTimeout` | 5 s + 5 s | first connect: TCP, then waiting for `WELCOME` |
| reconnect attempt | 2 s + 3 s | TCP, then `WELCOME`; a hung attempt is dropped and the next one starts |
| `QuitLinger` | 2 s | after `QUIT`, how long to wait for `BYE QUIT` before closing |

The server pings every 5 s when idle, so 15 s of silence means three missed pings. 70 s
is longer than the server's 60 s grace because the server starts counting only when it
notices the outage itself.

## Requests and replies

- Every request is pushed onto a FIFO of pending commands. A reply (`WELCOME`, `OK`,
  `ROOMS`, `JOINED`, `LEFT`, `FAIL`, `ERROR`, `BYE QUIT`) must belong to the **oldest**
  pending request, otherwise it is invalid data. `JOINED` must have seat 0 after
  `CREATE` and seat 1 after `JOIN`; `OK` is only valid for an action.
- `PONG` is not a request: it is sent straight back on `PING`.
- The UI cannot send what the protocol forbids. `ListRooms`, `CreateRoom`, `JoinRoom`
  only in the lobby and not twice at once; `Leave` in a room or game. Actions
  (`Pick`, `Step`, `PhaseThrough`, `Ability`, `EndTurn`, `Take`) need `Online`, the game,
  no `ActionPending` and the opponent online. `Step` / `PhaseThrough` / `Ability` /
  `EndTurn` also need the current `OPTIONS`, the hex in it, and no open shrine offer;
  they quote the `OPTIONS` version `v`.
- Sending an action drops the current `OPTIONS` (`ConsumeOptions`), so nothing can be
  clicked twice; the next `OPTIONS` block re-enables the board.

## Server messages

| Message | Handling |
|---|---|
| `WELCOME lobby` | `Online`, lobby, `LIST`; after an outage that was in a game: notice "The game ended while you were disconnected." |
| `WELCOME game <room> <seat>` | `Online`, new [[GameModel]]; the server resends the state (§4.4) |
| `FAIL` to `HELLO` | `VERSION_MISMATCH`, `DATA_MISMATCH`, `SERVER_FULL` → `Disconnected` with a reason |
| `BYE TIMEOUT` | treated as an outage → `Reconnecting` |
| `BYE PROTOCOL` / `REPLACED` / `SHUTDOWN` | `Disconnected` with a reason, no reconnect |
| `FAIL STALE`, `OFFER_CLOSED` | ignored; the new state is already on its way |
| `FAIL PAUSED`, `ROOM_LIMIT`, … | a notice; `NO_SUCH_ROOM` / `ROOM_FULL` also refresh the room list |
| `ERROR <code>` | a notice and a log line, no disconnect: a correct client never gets one, so it is a client bug, not bad server data |
| `OPPONENT_JOINED` | only in a waiting room → game |
| `LEFT` | lobby; during a game the client keeps waiting for `MATCH_ENDED … forfeit` to show the result |
| `MATCH_ENDED` | `MatchResult`, back to the lobby, `LIST`; the UI shows the result over the last board |
| `OPPONENT_STATUS` | seat must be the opponent's; sets `OpponentDeadline` and the opponent state |
| game messages and blocks | only in a game → [[GameModel]] |

Anything else (unknown command, wrong field count, value out of range, a message that
makes no sense in the current state) throws `ProtocolException`. `Poll` catches it,
logs the line, closes the connection and goes `Disconnected` with "The server sent invalid
data." (spec §12.2). It does not reconnect: the same server would send the same data.

## Outage, step by step

1. Silence for 15 s, the socket closes, or `BYE TIMEOUT` → `LoseConnection`: close the
   connection, forget pending requests and partial blocks, `Reconnecting`, notice
   "The server is unreachable. Reconnecting…".
2. Every 2 s a new [[Connection]] and `HELLO` with the same nick. The game on screen
   stays as it was, and nothing can be sent.
3. `WELCOME game` → a fresh [[GameModel]] filled from the resent `PLAYER`, `PICK_TURN`,
   `SNAPSHOT`, `OPTIONS`, `OFFER` (§4.4). `WELCOME lobby` → the game ended meanwhile
   (forfeit after 60 s).
4. After 70 s without success → `Disconnected`. The player can also cancel at any time
   (`Abandon()`, the "Cancel" button).
