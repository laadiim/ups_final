---
tags:
  - client/testing
---

# Client testing

How the [[Client]] is checked against the assignment's requirements. The server side is
in [[Server testing]]. Czech version: `client/README.md`, section *Ověřeno*.

## Tools

| Tool | What it does |
|---|---|
| `make test` | `client/tests/`: a console app that compiles `src/Net/**` (no Godot) and runs 18 tests |
| `make bots PORT=4242 MATCHES=3` | two [[Session]] objects (the same code as the GUI) play whole matches against a real server, random moves but only from `OPTIONS`; fails on any `ERROR` or invalid data |
| `godot --path client -- --autoplay …` | the real GUI playing by itself ([[Client UI]] dev mode), with screenshots |

```bash
cd client && make && make test
./server/build/agon-server --port 4242 &
cd client && make bots PORT=4242 MATCHES=10
godot --path client -- --nick a --autoplay --create --matches 2 --screenshots /tmp/a &
godot --path client -- --nick b --autoplay --matches 2 --screenshots /tmp/b
```

## Unit and fake-server tests (`make test`)

| Test | Checks |
|---|---|
| framer: lines, `\r\n`, empty lines · long line · non-printable byte | [[Connection]] framing limits |
| fields · message with a double space · foreign line inside a block | field parsers, `Message.Parse`, `BlockAssembler` |
| valid SNAPSHOT · SNAPSHOT with a wrong terrain length | [[GameModel]] snapshot order and checks |
| EVENTS and OPTIONS · OPTIONS off the board · slam into the board edge | events applied, options checked, the `slammed` exception |
| user input | `Session.ValidateInput`: address, port 1–65535, nick |
| fake server: login and lobby | handshake, `LIST` / `ROOMS`, `JOIN` / `JOINED`, then `PICK_TURN` puts it in hero select |
| fake server: random data | random bytes → `Disconnected`, "Server poslal neplatná data.", no reconnect |
| fake server: message in the wrong state | `HERO_PICKED` in the lobby → same |
| fake server: outage and reconnect | dropped socket → `Reconnecting` → `HELLO` again → `WELCOME game` |
| fake server: 15 s of silence | → `Reconnecting` |
| fake server: cannot connect for 70 s | → `Disconnected` with "Spojení se serverem bylo ztraceno." |

The fake servers are `TcpListener`s in the test process; the outage tests use the
injectable clock, so they take milliseconds.

## Against the real server

| Scenario | Requirement | Result |
|---|---|---|
| `make bots`, 10 matches in a row | stability, several games without restart | all finished, no `ERROR`, no invalid data |
| two GUI windows, `--autoplay --matches 2` | GUI, lobby after the game | two whole matches each, back to the lobby in between |
| network black-holed for 25 s (TCP proxy that stops forwarding) | short outage | 15 s silence → `Reconnecting`, banner with countdown; reconnect after the proxy resumed (`WELCOME game`), match finished. The opponent saw "nedostupný" with 60 s, then back online |
| black-holed for 82 s | long outage | server forfeited after 60 s; the opponent got `OPPONENT_STATUS gone`, `MATCH_ENDED … forfeit`, back to the lobby |
| `kill -9` the client mid-game, start it again with the same nick | killed client | `WELCOME game`, state restored, match finished |
| a fake server sending `/dev/urandom` after `WELCOME` | invalid data | log line "netisknutelný znak", message on the connect screen, no crash, no reconnect |
| `slammed` into the board edge (found in the first GUI run) | protocol agreement | client rejected `EV slammed 1 -5,1 1` on a radius-4 board as invalid; fixed in the client and in spec §9.2 ([[Slammed]]) |

The proxy and kill scripts were throwaway scripts, not in the repo. `server/tools/robustness.py`
has the same kind of proxy for the server tests. Before the demo, repeat the outage
cases on the lab PCs with real `iptables` (DROP for a short or long outage, REJECT for a
dropped connection).

## Not tested yet

- Windows and the lab PCs (UC-326): the build is the same .NET 10 code, but the export
  and the run there are unchecked.
- Godot export (`make export-linux` / `export-windows`): the export templates are not
  installed here.
- Local hot-seat mode: not implemented ([[Known gaps]]).
