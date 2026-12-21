// The Match front door: hero select, refusals that change nothing, forfeits,
// and whole random matches played only through apply()

#include "Arena.hpp"
#include "Check.hpp"

#include "rules/Match.hpp"
#include "rules/Random.hpp"

#include <climits>
#include <cstdio>
#include <sstream>
#include <string>
#include <type_traits>

using namespace test;

namespace {

/// Everything a refused action must leave untouched, as one string
std::string fingerprint(const Match &m) {
  std::ostringstream out;
  out << static_cast<int>(m.phase()) << '|' << m.pickTurn();
  for (int seat : {0, 1})
    out << ',' << (m.pickedHero(seat) ? static_cast<int>(*m.pickedHero(seat)) : -1);
  if (const MatchState *st = m.state()) {
    out << "|w" << st->roundsWon()[0] << st->roundsWon()[1] << "|n" << st->roundNumber()
        << "|i" << st->initiative();
    for (const UpgradeOffer &o : st->pendingOffers())
      out << "|o" << o.id << ':' << o.taken.size();
    for (const HeroState &h : st->heroes())
      out << "|h" << h.position.toString() << ',' << h.health << ',' << h.mp << ','
          << h.cooldownRemaining << ',' << h.ownTurnsTaken << ',' << h.sandalsUsedThisTurn
          << ',' << h.affectedByGorgonsGaze << ',' << h.upgrades().size();
    if (const RoundState *r = st->round()) {
      out << "|r" << r->turn() << ',' << r->active() << ',' << r->slicesUsed() << ','
          << r->abilityUsedThisTurn() << ',' << r->isOver() << ','
          << r->board().survivingRadius() << ',';
      for (Hex h : r->board().hexes())
        out << static_cast<int>(r->board().at(h));
      for (const auto &[h, claimant] : r->shrines())
        out << ';' << h.toString() << '=' << (claimant ? *claimant : -1);
    }
  }
  out << "|winner" << (m.winner() ? *m.winner() : -1);
  return out.str();
}

/// Applies an action that must be refused with `expected` and change nothing
void refused(Match &m, int seat, const Action &action, Error expected, const std::string &what) {
  const std::string before = fingerprint(m);
  const Result r = m.apply(seat, action);
  check(r.error == expected && r.events.empty() && fingerprint(m) == before, what);
}

void startedMatch(Match &m) {
  m.apply(0, Pick{HeroId::Achilles});
  m.apply(1, Pick{HeroId::Odysseus});
}

void heroSelect() {
  Match m(1);
  check(m.phase() == MatchPhase::HeroSelect && m.pickTurn() == 0 &&
            m.heroesOffered() == playableHeroes() && m.seatToAct() == 0,
        "match: hero select starts with seat 0 and every playable hero");

  refused(m, 1, Pick{HeroId::Achilles}, Error::NotYourTurn, "pick: not your turn");
  refused(m, 2, Pick{HeroId::Achilles}, Error::NotYourTurn, "pick: no such seat");
  refused(m, 0, Pick{HeroId::Atalanta}, Error::HeroUnavailable, "pick: an unplayable hero");
  refused(m, 0, Pick{static_cast<HeroId>(200)}, Error::HeroUnavailable, "pick: an unknown hero");
  refused(m, 0, Step{{0, 1}}, Error::WrongPhase, "pick: no moves during hero select");
  refused(m, 0, Take{1, UpgradeId::Vigor}, Error::WrongPhase, "pick: no upgrades either");

  Result r = m.apply(0, Pick{HeroId::Achilles});
  check(r.ok() && r.events == std::vector<Event>{HeroPicked{0, HeroId::Achilles}} &&
            m.pickTurn() == 1,
        "pick: seat 0 picks Achilles");
  const auto offered = m.heroesOffered();
  check(std::find(offered.begin(), offered.end(), HeroId::Achilles) == offered.end() &&
            offered.size() == playableHeroes().size() - 1,
        "pick: the second seat may not take the same hero");
  refused(m, 1, Pick{HeroId::Achilles}, Error::HeroUnavailable, "pick: no mirror matches");

  r = m.apply(1, Pick{HeroId::Odysseus});
  check(r.ok() && !r.events.empty() && r.events[0] == Event{HeroPicked{1, HeroId::Odysseus}} &&
            hasEvent(r.events, RoundStarted{1, 0}) && hasEvent<TurnBegan>(r.events),
        "pick: the second pick starts round 1, seat 0 first");
  check(m.phase() == MatchPhase::Playing && m.seatToAct() == 0 && m.round() &&
            m.state()->heroes()[0].definition().id == HeroId::Achilles &&
            m.state()->heroes()[1].definition().id == HeroId::Odysseus,
        "pick: the round is on with the picked heroes");
}

void refusalsChangeNothing() {
  Match m(2);
  startedMatch(m);
  const Hex odysseus = m.round()->hero(1).position;

  refused(m, 1, Step{odysseus.neighbour(3)}, Error::NotYourTurn, "act: not your turn");
  refused(m, 0, Step{{0, 0}}, Error::IllegalStep, "act: a step that is not adjacent");
  refused(m, 0, Step{{INT_MAX, INT_MIN}}, Error::IllegalStep, "act: a step far off the board");
  refused(m, 0, Phase{{-2, 4}}, Error::IllegalPhase, "act: Achilles has no sandals");
  refused(m, 0, UseAbility{{INT_MIN, 5}}, Error::IllegalTarget, "act: an ability off the board");
  refused(m, 0, Take{12345, UpgradeId::Vigor}, Error::UnknownOffer, "act: an unknown offer");
  refused(m, 0, Pick{HeroId::Perseus}, Error::WrongPhase, "act: no picks after hero select");
  refused(m, -1, EndTurn{}, Error::NotYourTurn, "act: no such seat");

  const Options o0 = m.options(0);
  const Options o1 = m.options(1);
  bool slicesAreSteps = true;
  for (const SlicePreview &s : o0.slices)
    slicesAreSteps = slicesAreSteps &&
                     std::find(o0.steps.begin(), o0.steps.end(), s.at) != o0.steps.end();
  check(!o0.steps.empty() && slicesAreSteps && o1.steps.empty() && !o1.abilityUsable,
        "options: only the active seat has any, slices are steps");

  const Result r = m.apply(0, Step{o0.steps.front()});
  check(r.ok() && hasEvent<Stepped>(r.events), "act: a listed step is accepted");
}

void forfeits() {
  Match m(3);
  startedMatch(m);
  const Result r = m.forfeit(0);
  check(r.ok() && r.events == std::vector<Event>{MatchEnded{1, MatchEndReason::Forfeit}} &&
            m.phase() == MatchPhase::Over && m.winner() == 1 && !m.seatToAct(),
        "forfeit: the other seat wins at once");
  refused(m, 1, EndTurn{}, Error::WrongPhase, "forfeit: nothing more after the end");
  check(m.forfeit(1).error == Error::WrongPhase, "forfeit: only once");

  Match early(4);
  check(early.forfeit(1).ok() && early.winner() == 0, "forfeit: also during hero select");
}

// ---- Random matches ----

struct Stats {
  int matches = 0;
  int unfinished = 0;
  int rounds = 0;
  int knockouts = 0;
  int deadlines = 0;
  int draws = 0;
  int shrineOffers = 0;
  int abilities = 0;
  int falls = 0;
  int phases = 0;
  int refusals = 0;
  int accidentallyLegal = 0;
};

Hex randomHex(Random &rng) {
  switch (rng.next(8)) {
  case 0:
    return {INT_MIN, INT_MAX};
  case 1:
    return {rng.next(-100000, 100000), rng.next(-100000, 100000)};
  default:
    return {rng.next(-6, 7), rng.next(-6, 7)};
  }
}

Action randomAction(Random &rng) {
  switch (rng.next(6)) {
  case 0:
    return Pick{static_cast<HeroId>(rng.next(10))};
  case 1:
    return Step{randomHex(rng)};
  case 2:
    return Phase{randomHex(rng)};
  case 3:
    return UseAbility{randomHex(rng)};
  case 4:
    return EndTurn{};
  default:
    return Take{rng.next(-1, 30), static_cast<UpgradeId>(rng.next(26))};
  }
}

template <class T> const T &pickOne(Random &rng, const std::vector<T> &from) {
  return from[static_cast<std::size_t>(rng.next(static_cast<int>(from.size())))];
}

/// A legal action for the seat to act, with a taste for fighting so rounds end
/// in knockouts as well as on the deadline
Action legalAction(const Match &m, int seat, Random &rng) {
  if (m.phase() == MatchPhase::HeroSelect)
    return Pick{pickOne(rng, m.heroesOffered())};

  const auto offers = m.openOffers(seat);
  if (!offers.empty()) {
    const UpgradeOffer &o = *offers.front();
    std::vector<UpgradeId> left;
    for (UpgradeId id : o.choices)
      if (std::find(o.taken.begin(), o.taken.end(), id) == o.taken.end())
        left.push_back(id);
    return Take{o.id, pickOne(rng, left)};
  }

  const Options o = m.options(seat);
  if (!o.slices.empty() && rng.next(10) < 7)
    return Step{pickOne(rng, o.slices).at};
  if (o.abilityUsable && rng.next(10) < 3)
    return UseAbility{pickOne(rng, o.abilityTargets)};
  if (!o.phases.empty() && rng.next(10) < 3)
    return Phase{pickOne(rng, o.phases)};
  if (o.steps.empty() || rng.next(10) < 2)
    return EndTurn{};

  // Half the time close in on the enemy, otherwise wander
  if (rng.next(2) == 0) {
    const Hex enemy = m.round()->hero(1 - seat).position;
    return Step{*std::min_element(o.steps.begin(), o.steps.end(), [&](Hex a, Hex b) {
      return distance(a, enemy) < distance(b, enemy);
    })};
  }
  return Step{pickOne(rng, o.steps)};
}

/// What is wrong after an accepted action, or empty if nothing is
std::string brokenInvariant(const Match &m) {
  const RoundState *r = m.round();
  if (!r)
    return {};
  const HeroState &a = r->hero(0);
  const HeroState &b = r->hero(1);
  if (a.position == b.position)
    return "both heroes on " + a.position.toString();
  for (const HeroState *h : {&a, &b}) {
    const std::string who = "hero " + std::to_string(h->index());
    if (!r->board().contains(h->position))
      return who + " off the board";
    if (h->health > h->maxHealth() || h->mp < 0)
      return who + " has impossible health or move points";
    if (!r->isOver() && !r->board().isPassable(h->position))
      return who + " stands on impassable " + h->position.toString();
    if (!r->isOver() && h->health <= 0)
      return who + " is down but the round goes on";
  }
  return {};
}

std::string describe(const Action &a) {
  return std::visit(
      [](const auto &x) -> std::string {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, Pick>)
          return "pick " + std::to_string(static_cast<int>(x.hero));
        else if constexpr (std::is_same_v<T, Step>)
          return "step " + x.to.toString();
        else if constexpr (std::is_same_v<T, Phase>)
          return "phase " + x.to.toString();
        else if constexpr (std::is_same_v<T, UseAbility>)
          return "ability " + x.target.toString();
        else if constexpr (std::is_same_v<T, EndTurn>)
          return "end turn";
        else
          return "take " + std::to_string(x.offerId) + " " +
                 std::to_string(static_cast<int>(x.upgrade));
      },
      a);
}

void playRandomMatch(std::uint64_t seed, Stats &stats) {
  Match m(seed);
  Random rng(seed * 7919 + 1);
  std::string failure; // the first thing that went wrong

  const auto fail = [&](int i, const std::string &what) {
    if (failure.empty())
      failure = "action " + std::to_string(i) + ": " + what;
  };

  for (int i = 0; i < 20000 && m.phase() != MatchPhase::Over; ++i) {
    // Now and then something a broken or hostile client might send
    if (rng.next(8) == 0) {
      const int seat = rng.next(-1, 3);
      const Action action = randomAction(rng);
      const std::string before = fingerprint(m);
      const Result r = m.apply(seat, action);
      if (r.ok()) {
        ++stats.accidentallyLegal;
        if (const std::string broken = brokenInvariant(m); !broken.empty())
          fail(i, "garbage " + describe(action) + " was legal and broke: " + broken);
      } else {
        ++stats.refusals;
        if (!r.events.empty() || fingerprint(m) != before)
          fail(i, "refused " + describe(action) + " from seat " + std::to_string(seat) +
                      " still changed the state");
      }
      continue;
    }

    const std::optional<int> seat = m.seatToAct();
    if (!seat) {
      fail(i, "nobody is to act in an unfinished match");
      break;
    }

    // With a shrine offer open, every move is refused until it is taken
    if (m.phase() == MatchPhase::Playing && !m.openOffers(*seat).empty()) {
      const std::string before = fingerprint(m);
      const Result r = m.apply(*seat, EndTurn{});
      if (r.error != Error::OfferPending || fingerprint(m) != before)
        fail(i, "a move with a shrine offer open was not refused cleanly");
    }

    const Action action = legalAction(m, *seat, rng);
    const Result r = m.apply(*seat, action);
    if (!r.ok())
      fail(i, "legal " + describe(action) + " from seat " + std::to_string(*seat) +
                  " refused with error " + std::to_string(static_cast<int>(r.error)));
    else if (const std::string broken = brokenInvariant(m); !broken.empty())
      fail(i, describe(action) + " broke: " + broken);

    for (const Event &e : r.events) {
      if (const auto *re = std::get_if<RoundEnded>(&e)) {
        ++stats.rounds;
        stats.knockouts += re->reason == RoundEndReason::Knockout;
        stats.deadlines += re->reason == RoundEndReason::Deadline;
        stats.draws += re->reason == RoundEndReason::Draw;
      } else if (const auto *oo = std::get_if<OfferOpened>(&e)) {
        stats.shrineOffers += oo->reason == OfferReason::Shrine;
      } else if (std::holds_alternative<AbilityUsed>(e)) {
        ++stats.abilities;
      } else if (std::holds_alternative<Fell>(e)) {
        ++stats.falls;
      } else if (std::holds_alternative<Phased>(e)) {
        ++stats.phases;
      }
    }
  }

  ++stats.matches;
  if (m.phase() != MatchPhase::Over)
    ++stats.unfinished;
  check(failure.empty(), "random match " + std::to_string(seed) + ": " + failure);
  check(m.phase() != MatchPhase::Over || m.winner().has_value(),
        "random match " + std::to_string(seed) + ": a finished match has a winner");
}

void randomMatches() {
  Stats stats;
  for (std::uint64_t seed = 0; seed < 200; ++seed)
    playRandomMatch(seed, stats);

  std::printf("  random matches: %d played (%d unfinished), %d rounds: %d knockouts, "
              "%d deadlines, %d draws; %d shrine offers, %d abilities, %d falls, %d passes; "
              "%d garbage actions refused, %d happened to be legal\n",
              stats.matches, stats.unfinished, stats.rounds, stats.knockouts, stats.deadlines,
              stats.draws, stats.shrineOffers, stats.abilities, stats.falls, stats.phases,
              stats.refusals, stats.accidentallyLegal);
  check(stats.unfinished == 0, "every random match finishes");
}

} // namespace

void runMatchTests() {
  heroSelect();
  refusalsChangeNothing();
  forfeits();
  randomMatches();
}
