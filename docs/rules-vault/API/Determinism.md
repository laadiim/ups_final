---
tags:
  - rules/api
  - rules/guide
---

# Determinism

Only the server rolls. Every random choice in a match is derived from the seed given to
[[Match.Match]] through [[Random.mixSeed]]:

| Roll | Seed |
|---|---|
| round map | `mixSeed({seed, roundNumber})` → [[MapGenerator.generate]] (retries `+1`, `+2`, …) |
| round-end offers | `mixSeed({seed, roundNumber, 0x0FFE})` |
| shrine offer | `mixSeed({seed, roundNumber, player, 0x5417})` |

[[Random]] is splitmix64 with unbiased bounded draws, platform independent. So
`(seed, RulesConfig, ordered list of (seat, Action))` reproduces a match bit for bit —
log those to replay bug reports, and use fixed seeds in tests.

The client never needs the PRNG: maps arrive as SNAPSHOT terrain strings, offers as
`OFFER` lists.
