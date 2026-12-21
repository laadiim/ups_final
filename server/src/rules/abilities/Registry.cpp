#include "rules/abilities/Abilities.hpp"

#include <stdexcept>
#include <string>

namespace Game::Rules {

namespace {

const MyrmidonCharge kCharge;
const HerculeanThrow kThrow;
const GorgonsGaze kGaze;
const BowOfIthaca kBow;
const UnimplementedAbility kUnimplemented;

const Ability *find(std::string_view id) {
  for (const Ability *a : {static_cast<const Ability *>(&kCharge),
                           static_cast<const Ability *>(&kThrow),
                           static_cast<const Ability *>(&kGaze),
                           static_cast<const Ability *>(&kBow)})
    if (a->id() == id)
      return a;
  return nullptr;
}

} // namespace

const Ability &abilityFor(const HeroDefinition &definition) {
  const Ability *a = find(definition.abilityId);
  return a ? *a : kUnimplemented;
}

bool isImplemented(const HeroDefinition &definition) {
  return find(definition.abilityId) != nullptr;
}

// Unreachable through the rules, which check canUse() and targets() first. A
// silent no-op would hide the bug, so it throws.
void UnimplementedAbility::execute(RoundState &, HeroState &hero, Hex,
                                   std::vector<Event> &) const {
  throw std::logic_error(std::string(hero.definition().abilityName) +
                         " is catalogued but not implemented");
}

} // namespace Game::Rules
