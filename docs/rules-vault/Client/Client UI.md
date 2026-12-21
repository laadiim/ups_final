---
tags:
  - client/ui
---

# Client UI

The Godot side of the [[Client]] (`client/src/Ui/`, namespace `Agon.Ui`). Every screen is
built in code (no `.tscn` per screen; `scenes/Main.tscn` only holds `App`). All text is
Czech. The screens only read [[Session]] and call its request methods; none of them
touches the network.

## Screens

`App` calls `Session.Poll()` every frame (inside a try/catch, so a bug cannot crash the
game) and shows the screen that matches the session:

| Session | Screen | What it does |
|---|---|---|
| `Link` is `Disconnected` or `Connecting` | `ConnectScreen` | address, port, nick; checked by `Session.ValidateInput` before connecting; remembered in `user://settings.cfg`; shows `DisconnectReason`; "Jak hrát" opens `HowToPlay` |
| `Place.Lobby`, `Place.Room` | `LobbyScreen` | room list (`ROOMS`), "Vstoupit", "Založit místnost", "Obnovit", "Odhlásit se"; in a room: "čekáte na soupeře…" and "Opustit místnost" |
| `Place.Game`, or `MatchResult` set | `GameScreen` | `HeroPick`, then `BoardView` + `HeroToken` ×2 + `Hud`; `MatchResultView` over the last board until "Zpět do lobby" |

`StatusOverlay` sits above every screen. While `Reconnecting`, the last lobby or game
screen stays visible under the banner and nothing can be sent.

## Always on screen (assignment requirement)

| Requirement | Where |
|---|---|
| the board | `BoardView` from the first SNAPSHOT on (hero pick comes before it), also under the match result |
| nicknames | `Hud` side panels (with "(vy)" for the player), the score line, the lobby header |
| whose turn | `Hud` banner "Jste na tahu" / "Na tahu je X", plus the turn number and the collapse countdown |
| server unreachable | `StatusOverlay` banner "Server je nedostupný, obnovuji spojení… (ještě N s)" with a "Zrušit" button |
| opponent unreachable | `StatusOverlay` banner with the seconds left of the 60 s grace, then "se nevrátil"; "nedostupný" beside the nick in the side panel |

Refusals and other `Notices` appear as toasts for 4.5 s.

## Board input

- `BoardView` draws terrain (palette from the GDD), claimed shrines, markers, a warning
  ring on the shore that falls next, and highlights **only** what the last `OPTIONS`
  listed: steps, slices (with the server's `PREVIEW` as an arrow and the expected
  damage on hover), phases, and ability targets in ability mode.
- Left click on a highlighted hex → `Step`, `PhaseThrough` or `Ability`. Right click or
  the "Schopnost" toggle leaves ability mode. "Konec tahu" → `EndTurn`.
- Upgrade offers are a panel of buttons → `Take`. "Opustit hru" asks first, because
  leaving is a forfeit.
- Hex layout is pointy-top: `x = √3·size·(q + r/2)`, `y = 1.5·size·r`, size 40 px
  (`HexLayout.cs`, see [[Coordinates]]).

## Dev mode

`--autoplay` adds an `Autoplay` node that plays random legal moves from `OPTIONS` (and
takes random upgrades), `--create` makes it open a room instead of joining one,
`--matches n` quits after n matches, `--screenshots dir` saves a PNG on every change of screen or
phase, otherwise every 3 s. Two autoplay windows play whole matches with no input. Used in [[Client testing]].
