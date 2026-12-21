---
tags:
  - protocol/home
---

# Protocol

The network protocol between `agon-server` and the client. **Source of truth:**
`shared/protocol.md` (Czech, version 1). These notes are an English digest of it with
links into the rules API; if they disagree, the spec wins — fix the note.

## Notes
- [[Protocol walkthrough]] — one session from `HELLO` to the first turns, as a sequence diagram
- [[Protocol messages]] — every message in both directions
- State machines:
  - [[Connection states (server)]] — one TCP connection: `HELLO`, ping, timeouts, strikes, `BYE`
  - [[Player states (server)]] — one nickname: lobby, room, game, offline grace, forfeit
  - [[Client game states]] — what the client shows and may send
  - [[Turn states]] — turns inside a round
  - [[Client connection states]] — connecting, automatic reconnect, giving up
  - [[Allowed requests]] — which request is legal in which state
- [[Server testing]] — how the server is checked against all of the above (`robustness.py`, ASan, bots)
- Client side: [[Client]] implements the client machines in [[Session]] and [[GameModel]];
  checked in [[Client testing]]
- Server side of the rules: [[Integration guide]] · [[Error mapping]] ·
  [[Translating events]] · [[Building SNAPSHOT]] · [[Building OPTIONS]] ·
  [[Parsing network input]]

## In one paragraph

Text lines over one TCP connection, `\n`-terminated, printable ASCII, at most 1024 bytes,
command plus space-separated fields. The server is authoritative: it validates every
action, resolves it with [[Match]] and broadcasts the result; the client only offers moves
the server listed in `OPTIONS`.

## Three kinds of messages

1. **Client request.** Gets **exactly one direct reply**: its success reply (`OK`,
   `ROOMS`, `JOINED`, `LEFT`, `WELCOME`, `BYE QUIT`), or `FAIL <code>` (legitimate
   refusal, no penalty), or `ERROR <code>` (invalid message, one strike; three strikes →
   `BYE PROTOCOL`). `PONG` is the exception — it is itself the reply to `PING`.
2. **Server announcement.** Sent when state changes (opponent's move, opponent joined or
   dropped, round over). Never answered.
3. **Blocks.** `SNAPSHOT`, `EVENTS`, `OPTIONS`: `X_BEGIN <v>` … `X_END`, processed whole.

## Ordering and versions

- The direct reply always comes **before** the announcements the request caused:
  `OK`, then `EVENTS`, then `OPTIONS`.
- Every block and `PICK_TURN` carries the state version `v`; actions quote it. A stale
  action gets `FAIL STALE` (no strike), which absorbs double clicks. On the server it is
  `Room::version_`, bumped once per successful `apply` or `forfeit`.

## Idle

When nothing happens the server sends `PING` every 5 s and the client answers `PONG`.
Nothing else goes over the wire.
