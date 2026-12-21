#include "rules/abilities/Abilities.hpp"

#include "rules/Combat.hpp"
#include "rules/RoundState.hpp"
#include "rules/Terrain.hpp"

#include <algorithm>

namespace Game::Rules {

namespace {

/// How far this enemy can really be thrown: Anchor shortens it, Tower Shield caps it
int reach(const HeroState &hero, const HeroState &enemy) {
  return std::min(std::max(0, hero.abilityPush() - enemy.pushResistance()),
                  enemy.maxPush());
}

/// R6's stoppers, with Heracles standing in for "the other hero"
bool stops(const RoundState &round, const HeroState &hero, Hex h) {
  return round.board().stopsPush(h) || h == hero.position;
}

} // namespace

bool HerculeanThrow::canUse(const RoundState &round, const HeroState &hero) const {
  return hero.abilityReady() &&
         adjacent(hero.position, round.enemyOf(hero).position);
}

std::vector<Hex> HerculeanThrow::targets(const RoundState &round,
                                         const HeroState &hero) const {
  if (!canUse(round, hero))
    return {};

  const HeroState &enemy = round.enemyOf(hero);
  const int distanceLeft = reach(hero, enemy);
  std::vector<Hex> result;

  for (Hex direction : kDirections) {
    Hex cur = enemy.position;
    for (int i = 0; i < distanceLeft; ++i) {
      const Hex next = cur + direction;

      if (stops(round, hero, next)) {
        // A stopper on the board may be picked; the edge of the board may not
        if (round.board().contains(next))
          result.push_back(next);
        break;
      }

      result.push_back(next);
      if (round.board().terrainAt(next) == Terrain::Chasm)
        break; // R8: the throw ends in the fall
      cur = next;
    }
  }
  return result;
}

void HerculeanThrow::execute(RoundState &round, HeroState &hero, Hex target,
                             std::vector<Event> &events) const {
  HeroState &enemy = round.enemyOf(hero);
  const Hex direction = pushDirection(enemy.position, target);
  const int hexes = distance(enemy.position, target);

  // Landing right in front of a stopper, or picking the stopper itself, throws
  // as far as he can and turns the rest into a slam
  const bool intoWall =
      stops(round, hero, target) || stops(round, hero, target + direction);
  const int pushed = intoWall ? reach(hero, enemy) : hexes;

  // The push is the damage plus extraPush, so this makes it exactly `pushed`
  // after Anchor takes its share off again
  Combat::apply(round, enemy, hero.abilityDamage(), direction, events,
                pushed + enemy.pushResistance() - hero.abilityDamage());
}

} // namespace Game::Rules
