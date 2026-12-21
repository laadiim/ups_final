#pragma once

#include "rules/abilities/Ability.hpp"

namespace Game::Rules {

/// Achilles, cooldown 3. Dash up to 4 hexes in a straight line, free of move
/// points. The first enemy in the path takes 2 damage and is pushed 2; Achilles
/// stops in the hex before them. The path must be clear of impassable hexes.
///
/// The target is the hex Achilles lands on. A hex short of the enemy is a dash
/// that does not strike; the hex right before them is the charge. When he is
/// already adjacent, the landing hex is the one he stands on.
class MyrmidonCharge final : public Ability {
public:
  static constexpr std::string_view kId = "myrmidon_charge";
  std::string_view id() const override { return kId; }
  bool canUse(const RoundState &round, const HeroState &hero) const override;
  std::vector<Hex> targets(const RoundState &round,
                           const HeroState &hero) const override;
  void execute(RoundState &round, HeroState &hero, Hex target,
               std::vector<Event> &events) const override;
};

/// Heracles, cooldown 4. Grab an adjacent enemy, deal 1 damage and hurl them up
/// to 3 hexes in any direction. Slam (R5) and chasm (R8) rules apply.
///
/// The target is where the enemy lands, on one of the six lines out of their
/// hex. A landing hex with a stopper right behind it throws at full strength,
/// since a slam is never worse for Heracles, and a stopper on the board (a
/// boulder, the Omphalos, Heracles himself) may be picked directly, which is how
/// an enemy already against a wall is thrown into it.
class HerculeanThrow final : public Ability {
public:
  static constexpr std::string_view kId = "herculean_throw";
  std::string_view id() const override { return kId; }
  bool canUse(const RoundState &round, const HeroState &hero) const override;
  std::vector<Hex> targets(const RoundState &round,
                           const HeroState &hero) const override;
  void execute(RoundState &round, HeroState &hero, Hex target,
               std::vector<Event> &events) const override;
};

/// Perseus, cooldown 4. Target an enemy within 3 in line of sight. On their next
/// turn they have zero move points; they may still use an ability. No damage,
/// no push. The Averted Eye reaches 4 and deals 1, still without a push.
class GorgonsGaze final : public Ability {
public:
  static constexpr std::string_view kId = "gorgons_gaze";
  std::string_view id() const override { return kId; }
  bool canUse(const RoundState &round, const HeroState &hero) const override;
  std::vector<Hex> targets(const RoundState &round,
                           const HeroState &hero) const override;
  void execute(RoundState &round, HeroState &hero, Hex target,
               std::vector<Event> &events) const override;
};

/// Odysseus, cooldown 3. Fire along a straight line up to 4 hexes. The first
/// enemy struck takes 2 damage and is pushed 2 (R4). Requires line of sight.
///
/// Line of sight is the binding constraint: an enemy within range whose segment
/// from the archer is clear may be struck, and the push travels along it.
class BowOfIthaca final : public Ability {
public:
  static constexpr std::string_view kId = "bow_of_ithaca";
  std::string_view id() const override { return kId; }
  bool canUse(const RoundState &round, const HeroState &hero) const override;
  std::vector<Hex> targets(const RoundState &round,
                           const HeroState &hero) const override;
  void execute(RoundState &round, HeroState &hero, Hex target,
               std::vector<Event> &events) const override;
};

/// A catalogued ability with no implementation yet. Never usable, so the rules
/// never execute it.
class UnimplementedAbility final : public Ability {
public:
  std::string_view id() const override { return "unimplemented"; }
  bool canUse(const RoundState &, const HeroState &) const override {
    return false;
  }
  std::vector<Hex> targets(const RoundState &, const HeroState &) const override {
    return {};
  }
  void execute(RoundState &, HeroState &, Hex, std::vector<Event> &) const override;
};

} // namespace Game::Rules
