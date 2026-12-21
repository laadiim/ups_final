#include "rules/abilities/Abilities.hpp"

#include "rules/Combat.hpp"
#include "rules/LineOfSight.hpp"
#include "rules/RoundState.hpp"

namespace Game::Rules {

bool BowOfIthaca::canUse(const RoundState &, const HeroState &hero) const {
  return hero.abilityReady();
}

std::vector<Hex> BowOfIthaca::targets(const RoundState &round,
                                      const HeroState &hero) const {
  if (!canUse(round, hero))
    return {};

  const Hex enemy = round.enemyOf(hero).position;
  if (distance(hero.position, enemy) > hero.abilityRange())
    return {};
  if (!LineOfSight::isClear(round.board(), hero.position, enemy))
    return {};
  return {enemy};
}

void BowOfIthaca::execute(RoundState &round, HeroState &hero, Hex target,
                          std::vector<Event> &events) const {
  HeroState &enemy = round.enemyOf(hero);
  Combat::apply(round, enemy, hero.abilityDamage(),
                pushDirection(hero.position, target), events,
                hero.abilityPush() - hero.abilityDamage());
}

} // namespace Game::Rules
