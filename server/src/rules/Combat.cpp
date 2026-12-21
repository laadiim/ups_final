#include "Combat.hpp"

#include "rules/RoundState.hpp"
#include "rules/Terrain.hpp"

#include <algorithm>

namespace Game::Rules::Combat {

namespace {

/// Steps 5 to 7: flat reductions with their floors, then multipliers, then
/// immunities
int applyDefences(const HeroState &target, int total) {
  for (const Reduction &r : target.reductions())
    total = std::max(r.floor, total - r.amount);
  total *= target.damageMultiplier();
  if (target.immune())
    total = 0;
  return total;
}

} // namespace

DamageOutcome resolve(const Board &board, const HeroState &target,
                      const HeroState &other, int raw, Hex direction,
                      const RulesConfig &rules, int extraPush) {
  // Step 2. Push distance from RAW damage, not from the total below.
  int remaining = std::max(0, raw - target.pushResistance() + extraPush);
  remaining = std::min(remaining, target.maxPush());

  // Step 3. Resolve the push one hex at a time.
  Hex pos = target.position;
  int travelled = 0;
  int slam = 0;
  bool fell = false;

  while (remaining > 0) {
    const Hex next = pos + direction;

    // R6: stopped by a boulder, the Omphalos, the board edge or the other hero
    if (board.stopsPush(next) || next == other.position) {
      slam = std::min(remaining, rules.slamCap) * rules.slamDamage;
      break;
    }

    // R8: a push does enter a chasm
    if (board.terrainAt(next) == Terrain::Chasm) {
      pos = next;
      fell = true;
      break;
    }

    pos = next;
    --remaining;
    ++travelled;
  }

  // Ironhide, Tower Shield, Bulwark. Falls still hurt.
  if (target.immuneToSlam())
    slam = 0;

  // Step 4
  int total = raw + (fell ? rules.chasmDamage : slam);

  // Steps 5 to 7
  total = applyDefences(target, total);

  Hex final = pos;
  if (fell)
    final = board.nearestFreeHex(pos, {other.position}).value_or(target.position);

  return {raw, travelled, fell ? 0 : slam, fell, total, final};
}

DamageOutcome previewSlice(const RoundState &round, const HeroState &hero,
                           Hex landing) {
  const HeroState &enemy = round.enemyOf(hero);
  const Hex direction = unitStep(landing, enemy.position);

  // Resolved against the attacker standing where they will be after the step,
  // since a hero blocks knockback (R6)
  HeroState after = hero;
  after.position = landing;

  const int extraPush =
      hero.has(UpgradeId::Momentum) && round.slicesUsed() == 0 ? 1 : 0;
  return resolve(round.board(), enemy, after, hero.effectiveSliceDamage(),
                 direction, round.rules(), extraPush);
}

DamageOutcome apply(RoundState &round, HeroState &target, int raw, Hex direction,
                    std::vector<Event> &events, int extraPush) {
  const HeroState &other = round.enemyOf(target);
  const DamageOutcome outcome = resolve(round.board(), target, other, raw,
                                        direction, round.rules(), extraPush);

  const Hex from = target.position;
  if (outcome.fell) {
    const Hex chasm = from + direction * (outcome.pushHexes + 1);
    if (outcome.pushHexes > 0)
      events.push_back(Pushed{target.index(), from,
                              from + direction * outcome.pushHexes,
                              outcome.pushHexes});
    events.push_back(Fell{target.index(), chasm, outcome.finalHex});
  } else {
    if (outcome.pushHexes > 0)
      events.push_back(
          Pushed{target.index(), from, outcome.finalHex, outcome.pushHexes});
    if (outcome.slam > 0)
      events.push_back(Slammed{target.index(),
                               from + direction * (outcome.pushHexes + 1),
                               outcome.slam});
  }

  target.position = outcome.finalHex;
  target.health -= outcome.wound;

  const int extra = outcome.fell ? round.rules().chasmDamage : outcome.slam;
  events.push_back(
      Damaged{target.index(), outcome.raw, extra, outcome.wound, target.health});

  if (target.isDown())
    round.endRound(1 - target.index(), RoundEndReason::Knockout, events);
  return outcome;
}

void drop(RoundState &round, HeroState &target, std::vector<Event> &events) {
  const HeroState &other = round.enemyOf(target);
  const std::optional<Hex> landing =
      round.board().nearestFreeHex(target.position, {other.position});

  const int wound = applyDefences(target, round.rules().chasmDamage);
  const Hex from = target.position;

  target.position = landing.value_or(target.position);
  target.health -= wound;

  events.push_back(Fell{target.index(), from, target.position});
  events.push_back(Damaged{target.index(), 0, round.rules().chasmDamage, wound,
                           target.health});

  if (target.isDown())
    round.endRound(1 - target.index(), RoundEndReason::Knockout, events);
}

} // namespace Game::Rules::Combat
