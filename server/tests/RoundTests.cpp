// Turn structure (§7), the collapsing shore (§8), shrines (§10.3) and death
// (R10) (C# tests/RoundTests.cs)

#include "Arena.hpp"
#include "Check.hpp"

#include "rules/MatchState.hpp"
#include "rules/Movement.hpp"
#include "rules/Random.hpp"

#include <string>

using namespace test;

namespace {

// ---- §7 Turn structure ----

void theSecondTurnCarriesTheExtraMovePoint() {
  const RulesConfig rules;
  Arena a({-2, 0}, {2, 0});
  a.begin();
  check(a.round.turn() == 1 && a.round.activeHero().mp == rules.mpBase,
        "turn 1 has the base move points");
  a.passTurn();
  check(a.round.turn() == 2 &&
            a.round.activeHero().mp == rules.mpBase + rules.secondsStep,
        "turn 2 carries the Second's Step");
  a.passTurn();
  check(a.round.activeHero().mp == rules.mpBase, "and only turn 2");
}

void turnsAlternateStrictlyAndTheCounterIsGlobal() {
  Arena a({-2, 0}, {2, 0});
  a.begin();
  bool ok = true;
  for (int expected = 2; expected <= 8; ++expected) {
    a.passTurn();
    ok = ok && a.round.turn() == expected &&
         a.round.active() == (expected % 2 == 1 ? 0 : 1);
  }
  check(ok, "turns alternate and the counter is global");
  check(a.heroes[0].ownTurnsTaken == 4 && a.heroes[1].ownTurnsTaken == 4,
        "four own turns each");
}

void cooldownsAreCountedInYourOwnTurns() {
  // "An ability with cooldown 3 used on your turn 4 is available again on your turn 7"
  Arena a({-4, 1}, {0, 1}, {}, hero(HeroId::Odysseus));
  a.begin();
  HeroState &odysseus = a.heroes[0];
  check(odysseus.abilityReady(), "cooldown: ready on turn 1");

  a.ability(a.heroes[1].position);
  check(odysseus.cooldownRemaining == 3, "cooldown: 3 after the shot");

  const int usedOn = odysseus.ownTurnsTaken;
  int guard = 0;
  while (!odysseus.abilityReady() && guard++ < 20)
    a.passTurn();
  check(odysseus.ownTurnsTaken == usedOn + 3, "cooldown counts own turns");
}

void aThirdQualifyingStepIsLegalButDealsNoDamage() {
  // R3: at most sliceCap slices deal damage in one turn
  Arena a({3, 0}, {2, 0}, {{{1, 1}, Terrain::Boulder}, {{1, 0}, Terrain::Boulder}});
  a.begin();
  HeroState &hero = a.heroes[0];
  hero.addUpgrade(UpgradeId::Fleet);

  a.step({3, -1});
  a.step({3, 0});
  check(a.round.slicesUsed() == 2, "two slices used");

  const int health = a.heroes[1].health;
  check(Movement::legalSlices(a.round, hero).empty(), "no slices once the cap is spent");

  a.step({3, -1});
  check(a.lastError == Error::None && a.heroes[1].health == health &&
            a.round.slicesUsed() == 2,
        "a third qualifying step is legal and deals nothing");
}

void unspentMovePointsAreLost() {
  Arena a({-2, 0}, {2, 0});
  a.begin();
  HeroState &hero = a.round.activeHero();
  check(hero.mp == 3, "3 MP at the start");
  a.end();
  check(hero.mp == 0, "unspent move points are lost");
}

void metisPaysOdysseusForNotBeingWhereTheFightingIs() {
  const RulesConfig rules;
  Arena far({-3, 0}, {2, 0}, {}, hero(HeroId::Odysseus));
  far.begin();
  check(far.heroes[0].mp == rules.mpBase + 1, "Metis: +1 MP away from the enemy");

  Arena close({1, 0}, {2, 0}, {}, hero(HeroId::Odysseus));
  close.begin();
  check(close.heroes[0].mp == rules.mpBase, "Metis: nothing when adjacent");
}

void achillesParityFlipsEachOfHisOwnTurns() {
  Arena a({-2, 0}, {2, 0}, {}, hero(HeroId::Achilles));
  const HeroState &achilles = a.heroes[0];

  a.begin();
  bool ok = achilles.inHeel(); // his first turn is odd
  a.passTurn();                // the opponent's turn, the state persists
  ok = ok && achilles.inHeel();
  a.passTurn(); // his second turn
  ok = ok && achilles.inIchor();
  a.passTurn();
  ok = ok && achilles.inIchor();
  a.passTurn(); // his third
  ok = ok && achilles.inHeel();
  check(ok, "Achilles' parity flips on each of his own turns");
}

// ---- §8 The collapsing shore ----

void theShoreFallsOnScheduleAndTheRoundEndsOnTheDeadline() {
  const RulesConfig rules;
  // Both heroes on the innermost ring, which never falls
  Arena a({1, 0}, {-1, 0});
  a.begin();

  std::vector<int> collapses;
  int guard = 0;
  while (!a.round.isOver() && guard++ < 100)
    for (const Event &e : a.passTurn())
      if (std::holds_alternative<RingCollapsed>(e))
        collapses.push_back(a.round.turn() - 1);

  check(collapses == std::vector<int>{18, 20, 22}, "rings fall on turns 18, 20 and 22");
  check(a.round.board().survivingRadius() == 1, "only the innermost ring is left");
  check(a.round.turn() == rules.roundDeadlineTurn(), "the round ends on the deadline");
}

void anExactTieAtTheDeadlineIsADraw() {
  Arena a({1, 0}, {-1, 0});
  a.begin();
  int guard = 0;
  while (!a.round.isOver() && guard++ < 100)
    a.passTurn();
  check(a.round.endReason() == RoundEndReason::Draw && !a.round.winner(),
        "an exact tie at the deadline is a draw");
}

void theDeadlineGoesToTheHeroWithMoreHealth() {
  Arena a({1, 0}, {-1, 0});
  a.begin();
  a.heroes[1].health -= 2;
  int guard = 0;
  while (!a.round.isOver() && guard++ < 100)
    a.passTurn();
  check(a.round.endReason() == RoundEndReason::Deadline && a.round.winner() == 0,
        "the deadline goes to the hero with more health");
}

void aHeroStandingOnACollapsingRingFalls() {
  const RulesConfig rules;
  Arena a(rules.startA(), rules.startB());
  a.begin();
  while (a.round.turn() < rules.collapseStart)
    a.passTurn();

  const int before = a.heroes[0].health;
  check(distance(Hex{}, a.heroes[0].position) == 4, "the hero stands on ring 4");

  a.end();
  check(a.heroes[0].health == before - rules.chasmDamage, "a hero on a falling ring is hurt");
  check(a.round.board().isPassable(a.heroes[0].position) &&
            distance(Hex{}, a.heroes[0].position) < 4,
        "and lands further in");
}

// ---- §10.3 Shrines ----

void aShrineIsClaimedOnlyInTheOpponentsHalf() {
  const Hex mine{1, 1};    // first player's half
  const Hex theirs{-1, -1}; // second player's half

  Arena a(theirs, {3, -3}, {{mine, Terrain::Shrine}, {theirs, Terrain::Shrine}});
  a.begin();
  check(a.round.shrines().at(theirs) == 0 && !a.round.shrines().at(mine),
        "hero 0 claims the shrine in the opponent's half");

  // A second claim does nothing; the shrine is dormant for the round
  a.heroes[0].position = theirs;
  a.passTurn();
  a.passTurn();
  check(a.round.shrines().at(theirs) == 0, "a claimed shrine stays claimed");
}

void youMayNotClaimTheShrineInYourOwnHalf() {
  const Hex mine{1, 1};
  Arena a(mine, {3, -3}, {{mine, Terrain::Shrine}});
  a.begin();
  check(!a.round.shrines().at(mine), "no claim in your own half");
}

// ---- R10 Death ----

void aKnockoutEndsTheRoundImmediately() {
  Arena a({3, 0}, {2, 0}, {{{1, 1}, Terrain::Boulder}, {{1, 0}, Terrain::Boulder}});
  a.begin();
  a.heroes[1].health = 2;

  const auto events = a.step({3, -1}); // 2 damage into stone
  check(a.round.isOver() && a.round.winner() == 0 &&
            a.round.endReason() == RoundEndReason::Knockout &&
            hasEvent<RoundEnded>(events),
        "a knockout ends the round at once");
}

void aFullRoundOnAGeneratedBoardAlwaysEnds() {
  bool ok = true;
  for (std::uint64_t seed = 0; seed < 50; ++seed) {
    MatchState match(hero(HeroId::Achilles), hero(HeroId::Odysseus), seed);
    RoundState &round = match.startRound();
    std::vector<Event> events;
    round.beginTurn(events);

    Random rng(seed);
    while (!round.isOver() && round.turn() < 60) {
      HeroState &h = round.activeHero();
      while (h.mp > 0 && !round.isOver()) {
        const auto steps = Movement::legalSteps(round, h);
        if (steps.empty())
          break;
        ok = ok && round.step(steps[rng.next(static_cast<int>(steps.size()))], events) ==
                       Error::None;
      }
      if (!round.isOver()) {
        round.endTurn(events);
        round.beginTurn(events);
      }
    }
    if (!round.isOver())
      check(false, "seed " + std::to_string(seed) + " never ended");
  }
  check(ok, "random legal steps are always accepted");
}

} // namespace

void runRoundTests() {
  theSecondTurnCarriesTheExtraMovePoint();
  turnsAlternateStrictlyAndTheCounterIsGlobal();
  cooldownsAreCountedInYourOwnTurns();
  aThirdQualifyingStepIsLegalButDealsNoDamage();
  unspentMovePointsAreLost();
  metisPaysOdysseusForNotBeingWhereTheFightingIs();
  achillesParityFlipsEachOfHisOwnTurns();
  theShoreFallsOnScheduleAndTheRoundEndsOnTheDeadline();
  anExactTieAtTheDeadlineIsADraw();
  theDeadlineGoesToTheHeroWithMoreHealth();
  aHeroStandingOnACollapsingRingFalls();
  aShrineIsClaimedOnlyInTheOpponentsHalf();
  youMayNotClaimTheShrineInYourOwnHalf();
  aKnockoutEndsTheRoundImmediately();
  aFullRoundOnAGeneratedBoardAlwaysEnds();
}
