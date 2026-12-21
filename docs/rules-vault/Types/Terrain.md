---
tags:
  - rules/enum
---

# Terrain

```cpp
enum class Terrain : std::uint8_t { Open, Scree, Boulder, Chasm, Shrine, Omphalos };
```
> `Game::Rules::Terrain` · `server/src/rules/Terrain.hpp` · GDD §4.4

| Value | Protocol char | Passable | Stops push | Blocks sight | Move cost |
|---|---|---|---|---|---|
| `Open` | `.` | yes | no | no | 1 |
| `Scree` | `s` | yes | no | no | `RulesConfig::screeCost` (2), 1 with Sure-footed / Winged Sandals |
| `Boulder` | `b` | no | **yes** | **yes** | impassable |
| `Chasm` | `c` | no | no (victim falls in, R8) | no | impassable |
| `Shrine` | `h` | yes | no | no | 1 |
| `Omphalos` | `o` | no | **yes** | **yes** | impassable |

Fallen rings become `Chasm`. Off the board counts as `Chasm` for
[[Board.terrainAt]], but **stops** a push ([[Board.stopsPush]]).

The protocol characters are **not** in the rules library; the network layer owns that
mapping (see [[Building SNAPSHOT]]).

Predicates: [[TerrainRules]].
