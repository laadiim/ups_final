---
tags:
  - client/class
---

# Connection

```csharp
public sealed class Connection(ConcurrentQueue<NetEvent> events)
```
> `Agon.Net.Connection` · `client/src/Net/Connection.cs` · part of [[Client]]

One TCP connection to the server, `System.Net.Sockets` only. One object serves **one**
connection attempt; [[Session]] makes a new one for every attempt and ignores events
whose `Source` is not the current connection.

## Members

| Member | What it does |
|---|---|
| `Start(host, port, timeout)` | starts the reader thread, which resolves the host (IPv4 addresses first), connects with a timeout, then starts the writer thread and reads |
| `Send(line)` | queues a line (without `\n`) for the writer thread; silently dropped after `Close` |
| `Close(flush = false)` | closes the socket; with `flush` the writer sends what is queued first (used for `QUIT`) |

## Events (into the queue, handled in the main thread)

| Event | When |
|---|---|
| `NetConnected` | TCP connected; [[Session]] sends `HELLO` |
| `NetConnectFailed(reason)` | DNS failure, refused, timeout |
| `NetLine(line)` | one complete line, already checked by `LineFramer` |
| `NetInvalid(reason)` | framing error; the connection closes itself |
| `NetClosed(reason)` | the server closed the connection or a socket error |

Reasons are short Czech texts ("server odmítl spojení", "vypršel čas na připojení", …)
shown to the player.

## Threads

- **Reader** (`agon-net-read`): connect, then `Receive` into a 4 KiB buffer, feed
  `LineFramer`, post one `NetLine` per line.
- **Writer** (`agon-net-write`): takes byte arrays from a `BlockingCollection` and sends
  them whole. A write error is not reported here; the reader sees the broken connection.
- Both are background threads, so a hung socket cannot keep the game from exiting.

## LineFramer

`client/src/Net/LineFramer.cs`, spec §1:

- a line may be at most 1024 bytes including `\n`; a longer one is a `ProtocolException`
  (→ `NetInvalid`), even if it arrives in pieces;
- only printable ASCII (32–126); `\r` is allowed only right before `\n` and dropped;
- empty lines are ignored;
- a line split across several `Receive` calls is joined.

Above the framer, `Message.Parse` (`Blocks.cs`) splits on single spaces (two spaces in a
row is an error) and requires an uppercase command. `BlockAssembler` collects
`X_BEGIN <v>` … `X_END` and allows only the line types of that block (SNAPSHOT: `MATCH`,
`PLAYER`, `BOARD`, `TURN`, `HERO`, `SHRINE`, `MARKER`; EVENTS: `EV`; OPTIONS: `STEPS`,
`SLICES`, `PREVIEW`, `PHASES`, `ABILITY`), at most 512 lines.
