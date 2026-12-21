#include "RoundState.hpp"

#include "rules/Combat.hpp"
#include "rules/Movement.hpp"
#include "rules/abilities/Ability.hpp"

#include <algorithm>
#include <set>
#include <utility>

namespace Game::Rules {

RoundState::RoundState(Board board, std::array<HeroState, 2> &heroes,
                       int firstPlayer)
    : board_(std::move(board)), heroes_(heroes), firstPlayer_(firstPlayer & 1),
      active_(firstPlayer & 1) {
  for (Hex h : board_.shrineHexes())
    shrines_[h] = std::nullopt;
}

std::optional<int> RoundState::turnsUntilCollapse() const {
  if (board_.survivingRadius() <= 1)
    return std::nullopt;
  const RulesConfig &r = rules();
  int next = r.collapseStart;
  if (turn_ >= r.collapseStart)
    next = turn_ + (r.collapseEvery - (turn_ - r.collapseStart) % r.collapseEvery) %
                       r.collapseEvery;
  return std::max(0, next - turn_);
}

// ---- Turn phases ----

void RoundState::beginTurn(std::vector<Event> &events) {
  if (isOver_)
    return;

  ++turn_;
  slicesUsed_ = 0;
  abilityUsedThisTurn_ = false;

  HeroState &hero = activeHero();
  ++hero.ownTurnsTaken;
  hero.previousTurnStart = hero.turnStartHex;
  hero.turnStartHex = hero.position;
  hero.sandalsUsedThisTurn = false;

  // Cooldowns count your own turns (§7.3)
  if (hero.cooldownRemaining > 0)
    --hero.cooldownRemaining;

  int mp = hero.mpPerTurn();

  // The Second's Step: the game's komi, the smallest unit there is (§7.4)
  if (turn_ == 2)
    mp += rules().secondsStep;

  // Metis: everything about Odysseus rewards not being where the fighting is
  if (hero.definition().passive == HeroPassive::Metis &&
      !adjacent(hero.position, enemy().position))
    mp += 1;

  if (hero.affectedByGorgonsGaze) {
    mp = 0;
    hero.affectedByGorgonsGaze = false;
  }

  hero.mp = mp;

  if (hero.definition().passive == HeroPassive::IchorAndHeel)
    events.push_back(ParityFlipped{hero.index(), hero.inHeel()});

  events.push_back(TurnBegan{hero.index(), turn_, mp});
  tryClaimShrine(hero, events);
}

Error RoundState::step(Hex target, std::vector<Event> &events) {
  if (isOver_)
    return Error::RoundOver;

  HeroState &hero = activeHero();
  HeroState &foe = enemy();

  if (!Movement::canStep(*this, hero, target))
    return Error::IllegalStep;

  const int cost = Movement::stepCost(board_, hero, target);
  hero.mp -= cost;

  const bool wasEngaged = adjacent(hero.position, foe.position);
  const Hex from = hero.position;
  hero.position = target;
  const bool nowEngaged = adjacent(hero.position, foe.position);

  events.push_back(Stepped{hero.index(), from, target, cost});

  // R2 and R3: adjacent before, adjacent after, and the cap not spent yet
  if (wasEngaged && nowEngaged && slicesUsed_ < rules().sliceCap) {
    ++slicesUsed_;
    const int raw = hero.effectiveSliceDamage();

    // Straight away from the hex the attacker finished the step on (R4)
    const Hex direction = unitStep(hero.position, foe.position);

    // Momentum: the first slice each turn pushes one hex further, no extra damage
    const int extraPush = hero.has(UpgradeId::Momentum) && slicesUsed_ == 1 ? 1 : 0;

    events.push_back(Sliced{hero.index(), foe.index(), raw});
    Combat::apply(*this, foe, raw, direction, events, extraPush);
  }
  return Error::None;
}

Error RoundState::phase(Hex target, std::vector<Event> &events) {
  if (isOver_)
    return Error::RoundOver;

  HeroState &hero = activeHero();
  if (!Movement::canPhase(*this, hero, target))
    return Error::IllegalPhase;

  const int cost = Movement::phaseCost(board_, hero, target);
  hero.mp -= cost;
  hero.sandalsUsedThisTurn = true;

  const Hex from = hero.position;
  hero.position = target;

  // canPhase() succeeded, so the hex in between exists
  const Hex through = *Movement::phaseThrough(from, target);
  events.push_back(Phased{hero.index(), from, through, target, cost});
  return Error::None;
}

Error RoundState::useAbility(Hex target, std::vector<Event> &events) {
  if (isOver_)
    return Error::RoundOver;

  HeroState &hero = activeHero();
  const Ability &ability = abilityFor(hero.definition());

  if (abilityUsedThisTurn_ || !ability.canUse(*this, hero))
    return Error::AbilityUnavailable;

  const std::vector<Hex> legal = ability.targets(*this, hero);
  if (std::find(legal.begin(), legal.end(), target) == legal.end())
    return Error::IllegalTarget;

  abilityUsedThisTurn_ = true;
  events.push_back(AbilityUsed{hero.index(), ability.id(), target});
  ability.execute(*this, hero, target, events);
  hero.cooldownRemaining = hero.abilityCooldown();
  return Error::None;
}

void RoundState::endTurn(std::vector<Event> &events) {
  if (isOver_)
    return;

  HeroState &hero = activeHero();
  hero.mp = 0;
  events.push_back(TurnEnded{hero.index(), turn_});

  const RulesConfig &r = rules();
  if (turn_ >= r.collapseStart && (turn_ - r.collapseStart) % r.collapseEvery == 0)
    collapse(events);

  if (isOver_)
    return;

  if (turn_ >= r.roundDeadlineTurn()) {
    resolveDeadline(events);
    return;
  }

  active_ = 1 - active_;
}

void RoundState::endRound(std::optional<int> winner, RoundEndReason reason,
                          std::vector<Event> &events) {
  if (isOver_)
    return;
  isOver_ = true;
  winner_ = winner;
  endReason_ = reason;
  events.push_back(RoundEnded{winner, reason});
}

// ---- Effects ----

void RoundState::tryClaimShrine(HeroState &hero, std::vector<Event> &events) {
  const auto it = shrines_.find(hero.position);
  if (it == shrines_.end() || it->second.has_value())
    return;

  // A shrine may only be claimed in the opponent's half (§10.3). Hero 0 owns the
  // first player's half, so the shrine they may claim is the one outside it.
  const bool opponentsHalf = hero.position.isFirstPlayerHalf() != (hero.index() == 0);
  if (!opponentsHalf)
    return;

  it->second = hero.index();
  events.push_back(ShrineClaimed{hero.index(), hero.position});
}

void RoundState::collapse(std::vector<Event> &events) {
  const int radius = board_.survivingRadius();
  const std::vector<Hex> lost = board_.collapseOutermostRing();
  if (lost.empty())
    return;

  events.push_back(RingCollapsed{radius, lost});

  const std::set<Hex> gone(lost.begin(), lost.end());
  for (Hex h : lost)
    shrines_.erase(h); // shrines on that ring are lost unclaimed
  std::erase_if(markers_, [&gone](const Marker &m) { return gone.count(m.where) > 0; });

  for (HeroState &hero : heroes_) {
    if (!gone.count(hero.position) || isOver_)
      continue;
    Combat::drop(*this, hero, events);
  }
}

void RoundState::resolveDeadline(std::vector<Event> &events) {
  const int a = heroes_[0].health;
  const int b = heroes_[1].health;
  if (a == b)
    endRound(std::nullopt, RoundEndReason::Draw, events);
  else
    endRound(a > b ? 0 : 1, RoundEndReason::Deadline, events);
}

} // namespace Game::Rules
