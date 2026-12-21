---
tags:
  - rules/enum
---

# HeroId

```cpp
enum class HeroId : std::uint8_t {
  Achilles, Heracles, Perseus, Odysseus, Atalanta, Ajax, Theseus, Orpheus,
};
```
> `Game::Rules::HeroId` · `server/src/rules/Heroes.hpp`

Roster order; also the index into [[HeroCatalog.heroCatalog]].

| Id | Protocol key | Ability id | Playable now |
|---|---|---|---|
| Achilles | `achilles` | `myrmidon_charge` | yes |
| Heracles | `heracles` | `herculean_throw` | yes |
| Perseus | `perseus` | `gorgons_gaze` | yes |
| Odysseus | `odysseus` | `bow_of_ithaca` | yes |
| Atalanta | `atalanta` | `hunters_snare` | no (ability missing) |
| Ajax | `ajax` | `shield_bash` | no (ability missing) |
| Theseus | `theseus` | `ariadnes_thread` | no (passive and ability missing) |
| Orpheus | `orpheus` | `song_of_charming` | no (passive and ability missing) |

Convert from the network with [[HeroCatalog.findHero]], never by casting an int.
