---
tags:
  - protocol/testing
---

# Server testing

How `agon-server` is checked against the assignment's network requirements (invalid
input, outages, stability). Everything here runs over real TCP sockets against the real
binary; the in-process tests (`make test`, `LobbyTests`) drive [[Match]] and `Lobby`
without sockets. Czech version: `server/README.md`, section *Stav*. The client is checked
in [[Client testing]] (including against this server).

## Tools

| Tool | What it does |
|---|---|
| `make test` | unit tests of the rules and `Lobby` (`server/tests/`, no framework) |
| `make asan` | Debug build with AddressSanitizer + UBSan into `server/build-asan/`; stands in for valgrind, which is not installed here |
| `server/tools/robustness.py` | 22 scenarios of invalid input and outages, each against its own server on a free port |
| `server/tools/play_match.py` | two bots (alice, bob) play one whole match, sending only moves from `OPTIONS` |
| `agon-server --help` | prints every option with its range and default, exits 0 (spec §14) |

```bash
cd server && make && make test && make asan
python3 server/tools/robustness.py server/build-asan/agon-server          # ~1 min
python3 server/tools/robustness.py server/build-asan/agon-server --long   # + 60 s outages, ~3 min
python3 server/tools/robustness.py server/build/agon-server -k random     # only matching scenarios
python3 server/tools/play_match.py 4242 7 /dev/null 120 run1_             # port seed log timeout nick-prefix
```

`robustness.py` exits non-zero if any scenario fails, if the server dies, or if the
server's output contains a sanitizer report. `play_match.py` exits 0 only when both bots
got `MATCH_ENDED` and neither got an `ERROR`; the nick prefix lets several matches run on
one server at once.

## Network loss without root

`iptables` needs root, so `robustness.py` puts a small TCP proxy between client and
server:

- **drop**: the proxy stops forwarding in both directions but keeps both sockets open,
  like `iptables -j DROP`. Under 15 s the connection survives; over 15 s the server sends
  `BYE TIMEOUT` ([[Connection states (server)]]).
- **reject**: the proxy resets both sides, like `-j REJECT --reject-with tcp-reset`.

Before the demo, repeat the DROP/REJECT cases once with real `iptables` on the lab
machines.

## Scenarios

| Scenario | Requirement | Expected behaviour |
|---|---|---|
| `random_bytes_before_hello` | random bytes | `BYE PROTOCOL`, server keeps running |
| `random_bytes_after_hello` | random bytes | `BYE PROTOCOL` in the lobby, other players unaffected |
| `random_bytes_mid_game` | random bytes | disconnect treated as an outage: opponent gets `OPPONENT_STATUS offline`, moves get `FAIL PAUSED` |
| `printable_garbage_lines` | nonsense messages | `ERROR`, third strike → `BYE PROTOCOL` |
| `well_formed_nonsense` | nonsense values | off-board hex, unknown hero/upgrade, `JOIN -1`, overflow → `ERROR INVALID_VALUE` |
| `wrong_state` | wrong state | e.g. `STEP` in the lobby → `ERROR` ([[Allowed requests]]) |
| `rule_violations` | breaking the rules | not your turn, illegal step → `ERROR` ([[Error mapping]]) |
| `framing` | framing | line over 1024 B, non-printable byte, one byte at a time |
| `hello_variants` | handshake | wrong version → `FAIL`; extra field, bad or too long nick, non-`HELLO` first line → `BYE PROTOCOL`; no `HELLO` in 5 s → `BYE TIMEOUT` |
| `limits` | player and room limits | `FAIL SERVER_FULL` on `HELLO`, `FAIL ROOM_LIMIT` on `CREATE` |
| `idle_ping` | ping only when idle | `PING` after 5 s of silence |
| `silent_client_times_out` | dead peer | `BYE TIMEOUT` after 15 s |
| `kill_and_resume` | killed client | resume by nickname, state restored, `FAIL PAUSED` meanwhile |
| `resume_during_hero_select_and_takeover` | killed client | resume in hero select; a second `HELLO` takes over (`BYE REPLACED`) |
| `short_loss_drop` | short loss | DROP ~5 s, connection survives |
| `loss_drop_beyond_timeout_then_reconnect` | short loss | DROP > 15 s, `BYE TIMEOUT`, client reconnects and resumes |
| `loss_reject` | short loss | REJECT, client reconnects and resumes |
| `long_outage_forfeit` (`--long`) | long loss | 60 s → forfeit, opponent back in the lobby |
| `both_offline` (`--long`) | long loss | both players away for 60 s: both come back to the lobby, the room is gone |
| `disconnect_in_waiting_room` | outage | creator dies in a room with no opponent: the room disappears (`FAIL NO_SUCH_ROOM`) |
| `leave_and_quit_mid_game` | lobby after the game | `LEAVE` / `QUIT` forfeit, the other player returns to the lobby |
| `parallel_rooms` | parallel rooms | 8 rooms at once, moves never leak between them |

## Results (last run)

- All 22 scenarios pass, on both the normal and the ASan build.
- 16 whole matches on one ASan server (10 in a row, then 6 at once): no memory error,
  no leak report at exit, open file descriptors 4 at the start and 4 at the end.
- No server bug was found; the only change was the `--help` option.

> [!warning] Endless draws
> 4 of those 16 bot matches hit the bots' 120 s timeout after about 120 drawn rounds in
> a row (an exact HP tie replays the round, [[RoundState.resolveDeadline]]). The server
> then forfeited the abandoned games correctly. It is a rules decision, not a server bug:
> see [[Known gaps]].

## When to rerun

After any change in `server/src/net`, `protocol`, `session` or `lobby`: `make test`,
then `robustness.py` on the ASan build, then a few `play_match.py` runs on one server.
