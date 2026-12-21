#include "rules/abilities/Abilities.hpp"

#include "rules/Combat.hpp"
#include "rules/LineOfSight.hpp"
#include "rules/RoundState.hpp"

namespace Game::Rules {

bool GorgonsGaze::canUse(const RoundState &, const HeroState &hero) const {
  return hero.abilityReady();
}

std::vector<Hex> GorgonsGaze::targets(const RoundState &round,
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

// The gaze only sets a flag. The enemy's next beginTurn() zeroes their move
// points after every bonus has been added, then clears it.
void GorgonsGaze::execute(RoundState &round, HeroState &hero, Hex target,
                          std::vector<Event> &events) const {
  HeroState &enemy = round.enemyOf(hero);
  enemy.affectedByGorgonsGaze = true;
  events.push_back(Petrified{enemy.index()});

  // The Averted Eye and Wrath add damage; the push stays zero whatever the damage
  if (hero.abilityDamage() > 0)
    Combat::apply(round, enemy, hero.abilityDamage(),
                  pushDirection(hero.position, target), events,
                  hero.abilityPush() - hero.abilityDamage());
}

} // namespace Game::Rules
