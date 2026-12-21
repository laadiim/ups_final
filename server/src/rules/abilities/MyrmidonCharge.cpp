#include "rules/abilities/Abilities.hpp"

#include "rules/Combat.hpp"
#include "rules/RoundState.hpp"

namespace Game::Rules {

bool MyrmidonCharge::canUse(const RoundState &, const HeroState &hero) const {
  return hero.abilityReady();
}

std::vector<Hex> MyrmidonCharge::targets(const RoundState &round,
                                         const HeroState &hero) const {
  if (!canUse(round, hero))
    return {};

  const Hex enemy = round.enemyOf(hero).position;
  std::vector<Hex> result;

  for (Hex direction : kDirections) {
    Hex cur = hero.position;
    for (int i = 1; i <= hero.abilityRange(); ++i) {
      const Hex next = cur + direction;

      if (next == enemy) {
        // He stops in the hex before them, even if that is his own
        result.push_back(cur);
        break;
      }

      // The path must be clear of impassable hexes
      if (!round.board().isPassable(next))
        break;

      cur = next;
      result.push_back(cur);
    }
  }
  return result;
}

void MyrmidonCharge::execute(RoundState &round, HeroState &hero, Hex target,
                             std::vector<Event> &events) const {
  HeroState &enemy = round.enemyOf(hero);

  // A dash of zero happens only when he is already adjacent; the direction is
  // then simply towards the enemy. Otherwise it is the last step of the dash.
  Hex direction;
  if (target == hero.position) {
    direction = unitStep(hero.position, enemy.position);
  } else {
    const std::vector<Hex> path = line(hero.position, target);
    direction = unitStep(path[path.size() - 2], target);
  }

  if (target != hero.position) {
    events.push_back(Stepped{hero.index(), hero.position, target, 0});
    hero.position = target;
  }

  if (target + direction != enemy.position)
    return; // a dash that stopped short strikes nothing

  Combat::apply(round, enemy, hero.abilityDamage(), direction, events,
                hero.abilityPush() - hero.abilityDamage());
}

} // namespace Game::Rules
