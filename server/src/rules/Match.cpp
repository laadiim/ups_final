#include "Match.hpp"

#include "rules/Combat.hpp"
#include "rules/Movement.hpp"
#include "rules/abilities/Ability.hpp"

#include <algorithm>

namespace Game::Rules {

namespace {

Result refuse(Error error) { return Result{error, {}}; }

} // namespace

Match::Match(std::uint64_t seed, const RulesConfig &rules)
    : seed_(seed), rules_(rules) {}

// ---- Queries ----

std::vector<HeroId> Match::heroesOffered() const {
  if (phase_ != MatchPhase::HeroSelect)
    return {};
  std::vector<HeroId> result;
  for (HeroId id : playableHeroes())
    if (picked_[1 - pickTurn_] != id)
      result.push_back(id);
  return result;
}

const RoundState *Match::round() const {
  return state_ ? state_->round() : nullptr;
}

std::vector<const UpgradeOffer *> Match::openOffers(int seat) const {
  std::vector<const UpgradeOffer *> result;
  if (!state_)
    return result;
  for (const UpgradeOffer &o : state_->pendingOffers())
    if (o.player == seat && !o.satisfied())
      result.push_back(&o);
  return result;
}

std::optional<int> Match::seatToAct() const {
  switch (phase_) {
  case MatchPhase::HeroSelect:
    return pickTurn_;
  case MatchPhase::Playing:
    // A shrine offer is always the active player's, so it does not change who acts
    if (const RoundState *r = round())
      return r->active();
    return std::nullopt;
  case MatchPhase::Upgrades:
    for (int seat : {0, 1})
      if (!openOffers(seat).empty())
        return seat;
    return std::nullopt;
  case MatchPhase::Over:
    return std::nullopt;
  }
  return std::nullopt;
}

Options Match::options(int seat) const {
  Options o;
  if (phase_ != MatchPhase::Playing)
    return o;
  const RoundState *r = round();
  if (!r || r->isOver() || r->active() != seat || !openOffers(seat).empty())
    return o;

  const HeroState &hero = r->activeHero();
  o.steps = Movement::legalSteps(*r, hero);
  for (Hex h : Movement::legalSlices(*r, hero)) {
    const Combat::DamageOutcome out = Combat::previewSlice(*r, hero, h);
    o.slices.push_back({h, out.wound, out.slam, out.fell, out.finalHex});
  }
  o.phases = Movement::legalPhases(*r, hero);

  const Ability &ability = abilityFor(hero.definition());
  if (!r->abilityUsedThisTurn() && ability.canUse(*r, hero)) {
    o.abilityTargets = ability.targets(*r, hero);
    o.abilityUsable = !o.abilityTargets.empty();
  }
  return o;
}

// ---- Actions ----

Result Match::apply(int seat, const Action &action) {
  if (seat != 0 && seat != 1)
    return refuse(Error::NotYourTurn);
  if (const auto *p = std::get_if<Pick>(&action))
    return pick(seat, p->hero);
  if (const auto *t = std::get_if<Take>(&action))
    return take(seat, *t);
  return act(seat, action);
}

Result Match::forfeit(int seat) {
  if (phase_ == MatchPhase::Over)
    return refuse(Error::WrongPhase);
  if (seat != 0 && seat != 1)
    return refuse(Error::NotYourTurn);
  Result result;
  endMatch(1 - seat, MatchEndReason::Forfeit, result.events);
  return result;
}

Result Match::pick(int seat, HeroId hero) {
  if (phase_ != MatchPhase::HeroSelect)
    return refuse(Error::WrongPhase);
  if (seat != pickTurn_)
    return refuse(Error::NotYourTurn);
  const std::vector<HeroId> offered = heroesOffered();
  if (std::find(offered.begin(), offered.end(), hero) == offered.end())
    return refuse(Error::HeroUnavailable);

  Result result;
  picked_[seat] = hero;
  result.events.push_back(HeroPicked{seat, hero});

  // Seat 0 picks first, then seat 1, then the first round starts
  if (seat == 0) {
    pickTurn_ = 1;
    return result;
  }

  state_ = std::make_unique<MatchState>(heroDefinition(*picked_[0]),
                                        heroDefinition(*picked_[1]), seed_, rules_);
  startRound(result.events);
  return result;
}

// The checks run in the order of protocol §9.4, so the first problem found is
// the one reported
Result Match::act(int seat, const Action &action) {
  if (phase_ != MatchPhase::Playing)
    return refuse(Error::WrongPhase);
  RoundState &r = *state_->round();
  if (seat != r.active())
    return refuse(Error::NotYourTurn);
  if (!openOffers(seat).empty())
    return refuse(Error::OfferPending);
  if (r.isOver())
    return refuse(Error::RoundOver);

  Result result;
  Error error = Error::None;

  if (const auto *s = std::get_if<Step>(&action)) {
    error = r.step(s->to, result.events);
  } else if (const auto *p = std::get_if<Phase>(&action)) {
    error = r.phase(p->to, result.events);
  } else if (const auto *a = std::get_if<UseAbility>(&action)) {
    error = r.useAbility(a->target, result.events);
  } else if (std::holds_alternative<EndTurn>(action)) {
    r.endTurn(result.events);
    if (!r.isOver()) {
      const std::size_t from = result.events.size();
      r.beginTurn(result.events);
      openShrineOffers(result.events, from);
    }
  }

  // The round only appends events on success, so nothing has changed
  if (error != Error::None)
    return refuse(error);

  afterAction(result.events);
  return result;
}

Result Match::take(int seat, const Take &t) {
  if (phase_ != MatchPhase::Playing && phase_ != MatchPhase::Upgrades)
    return refuse(Error::WrongPhase);

  const bool owned =
      std::any_of(offerOwners_.begin(), offerOwners_.end(), [&](const auto &o) {
        return o.first == t.offerId && o.second == seat;
      });
  if (!owned)
    return refuse(Error::UnknownOffer);

  Error error = state_->take(t.offerId, t.upgrade);
  // The offer was this player's, so if it is gone it was closed: fully taken,
  // or dropped when its round ended
  if (error == Error::UnknownOffer)
    error = Error::OfferClosed;
  if (error != Error::None)
    return refuse(error);

  Result result;
  result.events.push_back(UpgradeTaken{seat, t.offerId, t.upgrade});

  if (phase_ == MatchPhase::Upgrades && openOffers(0).empty() &&
      openOffers(1).empty())
    startRound(result.events);
  return result;
}

// ---- Flow ----

void Match::startRound(std::vector<Event> &events) {
  phase_ = MatchPhase::Playing;
  RoundState &r = state_->startRound();
  events.push_back(RoundStarted{state_->roundNumber(), r.firstPlayer()});

  const std::size_t from = events.size();
  r.beginTurn(events);
  openShrineOffers(events, from);
}

void Match::openShrineOffers(std::vector<Event> &events, std::size_t from) {
  // Collected first, announcing appends to `events`
  std::vector<int> claimants;
  for (std::size_t i = from; i < events.size(); ++i)
    if (const auto *c = std::get_if<ShrineClaimed>(&events[i]))
      claimants.push_back(c->hero);
  for (int player : claimants)
    announceOffer(state_->shrineOffer(player), events);
}

void Match::afterAction(std::vector<Event> &events) {
  const RoundState *r = state_->round();
  if (!r || !r->isOver())
    return;

  state_->finishRound();

  if (const std::optional<int> champion = state_->champion()) {
    endMatch(*champion, MatchEndReason::Rounds, events);
    return;
  }

  for (const UpgradeOffer &o : state_->pendingOffers())
    announceOffer(o, events);

  // A draw gives no upgrades and the round is replayed at once
  if (openOffers(0).empty() && openOffers(1).empty())
    startRound(events);
  else
    phase_ = MatchPhase::Upgrades;
}

void Match::announceOffer(const UpgradeOffer &offer, std::vector<Event> &events) {
  offerOwners_.emplace_back(offer.id, offer.player);
  if (!offer.satisfied())
    events.push_back(
        OfferOpened{offer.id, offer.player, offer.picks, offer.reason, offer.choices});
}

void Match::endMatch(int winner, MatchEndReason reason, std::vector<Event> &events) {
  phase_ = MatchPhase::Over;
  winner_ = winner;
  endReason_ = reason;
  events.push_back(MatchEnded{winner, reason});
}

} // namespace Game::Rules
