---
tags:
  - protocol/state-machine
---

# Connection states (server)

One TCP connection on the server (`net::Connection`, driven by `net::Server`). It lives
exactly as long as the socket; the player behind it ([[Player states (server)]]) can
outlive it. Spec §5.1.

```mermaid
stateDiagram-v2
    [*] --> AwaitingHello : accept()
    AwaitingHello --> LoggedIn : valid HELLO / WELCOME
    AwaitingHello --> Closing : any other first message / BYE PROTOCOL
    AwaitingHello --> Closing : 5 s without HELLO / BYE TIMEOUT
    AwaitingHello --> Closing : wrong version, wrong data hash, server full / FAIL
    LoggedIn --> LoggedIn : request / reply
    LoggedIn --> LoggedIn : 5 s nothing sent / PING
    LoggedIn --> LoggedIn : invalid message / ERROR (strike 1 and 2)
    LoggedIn --> Closing : third strike / BYE PROTOCOL
    LoggedIn --> Closing : 15 s nothing received / BYE TIMEOUT
    LoggedIn --> Closing : QUIT / BYE QUIT
    LoggedIn --> Closing : same nick connected elsewhere / BYE REPLACED
    LoggedIn --> Closing : server shutting down / BYE SHUTDOWN
    LoggedIn --> Closed : socket died, output queue overflow
    Closing --> Closed : one attempt to flush, close()
    Closed --> [*]
```

- In both live states a line over 1024 bytes or a non-printable byte is an immediate
  `BYE PROTOCOL` (`Lobby::onLine`, `Server::readFrom`).
- **Closing** lasts one pass of the `poll()` loop (`Connection::closing`): nothing more
  is read, the rest of `out` (including `BYE`) is sent once without waiting.
- When a logged-in connection closes, `Lobby::onDisconnect` treats it as a **lost
  connection** for the player, whatever the reason (`BYE PROTOCOL`, `BYE TIMEOUT`, crash).
  Only `QUIT` and `BYE REPLACED` detach the player first, so they are not outages.

## Timers and limits

| What | Value | Counted from / applies to | Code |
|---|---|---|---|
| waiting for `HELLO` | 5 s | accept | `kHelloTimeout` |
| `PING` | 5 s | last message sent; only after `HELLO` and with an empty output queue | `kPingAfter` |
| silence | 15 s | last bytes received (anything, not only `PONG`) | `kSilenceTimeout` |
| strikes | 3 | per connection; a new connection starts at 0 | `kMaxStrikes` |
| output queue | 256 KiB | a client that does not read; closed without `BYE` | `kMaxOutput` |
| open connections | `max_players` + 32 | all connections, also before `HELLO`; extra ones are closed at once | `Server::acceptAll` |

Constants are in `server/src/net/Connection.hpp` and `server/src/net/Server.cpp`.

Tested over real sockets: [[Server testing]] (`hello_variants`, `framing`, `printable_garbage_lines`, `idle_ping`, `silent_client_times_out`, `limits`).
