#pragma once

#include "rules/Event.hpp"
#include "rules/Heroes.hpp"
#include "rules/HeroState.hpp"
#include "rules/Hex.hpp"

#include <string_view>
#include <vector>

namespace Game::Rules {

class RoundState;

/// A hero's active. Abilities are limited by their cooldown alone and never
/// cost move points (§7.2).
class Ability {
public:
  virtual ~Ability() = default;

  /// Same as HeroDefinition::abilityId
  virtual std::string_view id() const = 0;

  /// Off cooldown, and anything else the ability needs
  virtual bool canUse(const RoundState &round, const HeroState &hero) const = 0;

  /// Hexes the player may pick. The client highlights exactly these.
  virtual std::vector<Hex> targets(const RoundState &round,
                                   const HeroState &hero) const = 0;

  /// Carries the ability out. Only called with a target from targets().
  virtual void execute(RoundState &round, HeroState &hero, Hex target,
                       std::vector<Event> &events) const = 0;
};

/// The ability of a hero. Heroes whose ability is not implemented get one that
/// can never be used.
const Ability &abilityFor(const HeroDefinition &definition);

bool isImplemented(const HeroDefinition &definition);

} // namespace Game::Rules
