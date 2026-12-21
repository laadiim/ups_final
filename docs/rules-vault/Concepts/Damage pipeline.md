---
tags:
  - rules/concept
---

# Damage pipeline

R9 / §13.3, implemented by [[Combat.resolve]] and applied by [[Combat.apply]].

1. **Raw damage** from the source (slice: [[HeroState.effectiveSliceDamage]]; ability: [[HeroState.abilityDamage]]).
2. **Push distance** from raw: `raw - pushResistance (Anchor) + extraPush`, at least 0,
   capped by `maxPush` (Tower Shield / Bulwark → 1). `extraPush` = +1 Momentum on the
   first slice, or `abilityPush - abilityDamage` for abilities.
3. **Resolve the push** hex by hex along the direction:
   - stopper (boulder, Omphalos, board edge, the other hero) → stop; slam =
     `min(remaining, slamCap) × slamDamage`;
   - chasm → the target falls in, stop.
   Slam is zeroed for Ironhide / Tower Shield / Bulwark.
4. **Total** = raw + (fell ? `chasmDamage` : slam).
5. **Reductions**: for each [[Reduction]] (Aegis, Nemean Hide) `total = max(floor, total - amount)`.
6. **Multiplier**: Achilles in Heel ×2.
7. **Immunity**: Achilles in Ichor → 0. (Pushes are never affected by 5–7.)
8. **Apply**: move to the end hex (after a fall: [[Board.nearestFreeHex]]), subtract the
   wound, knockout (`health <= 0`) ends the round for the other seat.

Events: `Pushed` → `Fell` or `Slammed` → `Damaged` → (`RoundEnded`).

A ring collapsing under a hero uses [[Combat.drop]]: steps 4–8 with raw 0 and the chasm
damage, no push.
