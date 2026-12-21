---
tags:
  - rules/class
cpp: "Game::Rules::Random"
header: "server/src/rules/Random.hpp"
source: "server/src/rules/Random.cpp"
---

# Random

> `Game::Rules::Random` · class · `server/src/rules/Random.hpp` · `server/src/rules/Random.cpp`

**Small deterministic PRNG (splitmix64) replacing C# System.Random.**

Only the server rolls (map generation, upgrade draws), so it does not have to match
the client, only give the same sequence for the same seed on every platform. All
randomness in a [[Match]] is derived from the match seed via [[Random.mixSeed]], so
a whole match is reproducible from `(seed, actions)`. See [[Determinism]].

## Methods
| Member | Kind | Summary |
|---|---|---|
| [[Random.Random\|Random]] | constructor | Seeds the generator. |
| [[Random.nextU64\|nextU64]] | public | Next raw 64-bit value (splitmix64 step and scramble). |
| [[Random.next\|next]] | public | Uniform integer in `[0, max)` or `[min, max)`, without modulo bias. |
| [[Random.bounded\|bounded]] | private | Uniform value in `[0, n)` for `n > 0`, by rejection sampling (no modulo bias). |
| [[Random.mixSeed\|mixSeed]] | free function | Combines numbers into one seed (`h = h * 31 + v`, starting at 17), same in every process. |
