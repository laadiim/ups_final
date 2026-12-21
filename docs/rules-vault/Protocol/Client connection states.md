---
tags:
  - protocol/state-machine
---

# Client connection states

The client's connection to the server, including automatic reconnect. Spec §5.5, §4.3,
§12.2. Implemented by [[Session]] (`Session.Link`: `Disconnected`, `Connecting`,
`Online` = **Connected** here, `Reconnecting`); tested in [[Client testing]].

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Connecting : player enters address, port and nick
    Connecting --> Connected : TCP connection, HELLO / WELCOME
    Connecting --> Disconnected : cannot connect, FAIL (version, data, server full)
    Connected --> Reconnecting : connection dropped, 15 s silence, BYE TIMEOUT
    Reconnecting --> Reconnecting : new attempt every 2 s (TCP, HELLO with the same nick)
    Reconnecting --> Connected : WELCOME lobby or WELCOME game
    Reconnecting --> Disconnected : 70 s without success
    Reconnecting --> Disconnected : player cancels
    Connected --> Disconnected : invalid message from the server
    Connected --> Disconnected : BYE PROTOCOL, REPLACED, SHUTDOWN
    Connected --> Disconnected : QUIT / BYE QUIT
```

- **Connected** contains [[Client game states]].
- **Reconnecting** needs no action from the player. The client visibly shows "server
  unreachable, reconnecting…" and the player cannot play. After `WELCOME game` the state
  is resent (see [[Player states (server)]]); after `WELCOME lobby` the game ended in
  the meantime.
- Each attempt gets at most 2 s for TCP and 3 s for `WELCOME`, so a hung attempt does not
  delay the next one (first connect: 5 s + 5 s). Details in [[Session]].
- 70 s is longer than the server's 60 s grace because the server only starts counting
  once it has noticed the outage itself.
- Every move to **Disconnected** except `QUIT` shows the reason ("connection lost",
  "server sent invalid data", "nick connected from elsewhere", …), returns to the connect
  screen and does **not** reconnect on its own.
- Design choices made here (not dictated by the assignment): `BYE TIMEOUT` counts as an
  outage and reconnects; `BYE PROTOCOL` / `REPLACED` / `SHUTDOWN` do not.
