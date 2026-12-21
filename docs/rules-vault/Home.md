---
tags:
  - rules/home
---

# Agon rules — vault

Documentation of the C++ rules library `agon_rules` (`server/src/rules/`, namespace
`Game::Rules`), ported from the C# `Agon.Core`, the network protocol built on it, and
the Godot client (`client/`).
Start with **[[Rules API]]** if you are building the server or client around it,
**[[Protocol]]** for what goes over the wire, and **[[Client]]** for the Godot client.

## API (what the app calls)
- [[Rules API]] — overview and the whole surface in one table
- [[Integration guide]] · [[Error mapping]] · [[Translating events]] · [[Building SNAPSHOT]] · [[Building OPTIONS]]
- [[Parsing network input]] · [[Safety and exceptions]] · [[Determinism]] · [[Known gaps]]
- Facade: [[Match]] · [[Result]]
- Inputs: [[Action]] ([[Pick]], [[Step]], [[Phase]], [[UseAbility]], [[EndTurn]], [[Take]])
- Outputs: [[Error]] · [[Events]] · [[Options]] · [[SlicePreview]] · [[MatchPhase]]
- Enums: [[RoundEndReason]] · [[MatchEndReason]] · [[OfferReason]]

## Protocol (network)
- [[Protocol]] — overview; source of truth is `shared/protocol.md`
- [[Protocol walkthrough]] · [[Protocol messages]] · [[Allowed requests]]
- State machines: [[Connection states (server)]] · [[Player states (server)]] ·
  [[Client game states]] · [[Turn states]] · [[Client connection states]]
- [[Server testing]] — invalid input, outages and stability, checked over real sockets

## Client (Godot / C#)
- [[Client]] — overview: layers, threads, build and run
- [[Connection]] · [[Session]] · [[GameModel]] · [[Client UI]]
- [[Client testing]] — unit and fake-server tests, bots, GUI runs with outages

## Classes (state the app reads)
| Class | Role |
|---|---|
| [[MatchState]] | heroes, score, initiative, offers across rounds |
| [[RoundState]] | one round: board, turns, shrines, markers |
| [[HeroState]] | one hero: position, HP, MP, cooldown, upgrades, derived stats |
| [[Board]] | terrain and collapsing shore |
| [[Hex]] | axial coordinate |
| [[UpgradeOffer]] | an upgrade offer |
| [[DamageOutcome]] | result of one hit |
| [[RulesConfig]] | every tunable number |
| [[HeroDefinition]] | catalog entry of a hero |
| [[Random]] | seeded PRNG |
| [[Ability]] | base of [[MyrmidonCharge]], [[HerculeanThrow]], [[GorgonsGaze]], [[BowOfIthaca]], [[UnimplementedAbility]] |

## Modules (free functions)
[[HexMath]] · [[TerrainRules]] · [[Movement]] · [[Combat]] · [[LineOfSight]] ·
[[MapGenerator]] · [[HeroCatalog]] · [[UpgradeCatalog]] · [[AbilityRegistry]]

## Types
[[Terrain]] · [[HeroId]] · [[HeroPassive]] · [[UpgradeId]] · [[UpgradePool]] ·
[[UpgradeDefinition]] · [[Reduction]] · [[Marker]] · [[kDirections]] · [[Nudge]] ·
[[kImpassableCost]] · [[MapGenerator.Result]]

## Concepts
[[Coordinates]] · [[Damage pipeline]] · [[Round flow]]

## Dependency order
```mermaid
graph LR
  Hex --> Board --> LineOfSight
  RulesConfig --> Board
  Terrain --> Board
  Upgrades --> Heroes --> HeroState
  Board --> Movement
  HeroState --> Movement --> Combat --> Abilities --> RoundState
  Random --> MapGenerator --> MatchState
  RoundState --> MatchState --> Match
```

## Conventions of this vault
- One folder per class / module; the overview note has the folder's name, and every
  method has its own note `Class.method`.
- Notes are generated from the code at the time of writing — when the code changes,
  update the matching note. `kind` in each method's properties says public / private /
  internal.
