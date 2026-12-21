// GDD §12: "Every number below was produced by a reference implementation of the
// rules, not by hand." These are those numbers (C# tests/CombatTests.cs).

#include "Arena.hpp"
#include "Check.hpp"

#include "rules/Combat.hpp"
#include "rules/MapGenerator.hpp"
#include "rules/Movement.hpp"

#include <algorithm>
#include <string>

using namespace test;

namespace {

// Staged away from the origin, which is always the impassable Omphalos
const Hex kDefender{2, 0};
const Hex kAttacker{3, 0};
const Hex kNorthSlice{3, -1}; // pushes the defender SW, to (1,1)
const Hex kSouthSlice{3, 0};  // pushes the defender W, to (1,0)

const std::vector<Paint> kPocket{{{1, 1}, Terrain::Boulder}, {{1, 0}, Terrain::Boulder}};

// ---- §12.1 Two damage in the open ----

void twoDamageInTheOpen() {
  Arena a(kAttacker, kDefender);
  a.begin();
  HeroState &hero = a.heroes[0];
  HeroState &enemy = a.heroes[1];

  check(hero.mp == 3, "open: the attacker starts with 3 MP");
  const int start = enemy.health;

  // MP 1: a slice. One damage and the defender is pushed a hex away.
  a.step(kNorthSlice);
  check(enemy.health == start - 1 && distance(hero.position, enemy.position) == 2 &&
            a.round.slicesUsed() == 1,
        "open: the first slice deals 1 and pushes 1");

  // MP 2: the chase. It did not start adjacent, so it is not a slice.
  a.step(kDefender);
  check(enemy.health == start - 1 && a.round.slicesUsed() == 1,
        "open: the chase is not a slice");

  // MP 3: contact again, the attacker circles for the second slice
  const auto second = Movement::legalSlices(a.round, hero);
  check(!second.empty(), "open: a second slice is offered");
  if (!second.empty())
    a.step(second[0]);
  check(enemy.health == start - 2 && a.round.slicesUsed() == 2 && hero.mp == 0,
        "open: two damage for three move points");
}

// ---- §12.2 Four damage in a pocket ----

void fourDamageInAPocket() {
  Arena a(kAttacker, kDefender, kPocket);
  a.begin();
  HeroState &hero = a.heroes[0];
  HeroState &enemy = a.heroes[1];
  const int start = enemy.health;

  // A slice into stone: the unspent hex of push becomes slam damage
  a.step(kNorthSlice);
  check(enemy.health == start - 2 && enemy.position == kDefender &&
            distance(hero.position, enemy.position) == 1,
        "pocket: the first slice slams for 2 total and the defender stays");

  a.step(kSouthSlice);
  check(enemy.health == start - 4 && enemy.position == kDefender,
        "pocket: the second slice slams into the other boulder");
  check(hero.mp == 1 && a.round.slicesUsed() == 2, "pocket: one move point to spare");
}

void aSingleBoulderIsWorthThreeNotFour() {
  Arena a(kAttacker, kDefender, {{{1, 1}, Terrain::Boulder}});
  a.begin();
  const int start = a.heroes[1].health;
  a.step(kNorthSlice);
  a.step(kSouthSlice);
  check(a.heroes[1].health == start - 3, "a single boulder is worth 3, not 4");
}

void samePocketWithOneMightIsEightDamage() {
  Arena a(kAttacker, kDefender, kPocket);
  a.begin();
  a.heroes[0].addUpgrade(UpgradeId::Might);
  const int start = a.heroes[1].health;
  a.step(kNorthSlice);
  a.step(kSouthSlice);
  check(a.heroes[1].health == start - 8, "the same pocket with one Might is 8 damage");
}

void targetOnAChasmRimIsFourDamageForOneMovePoint() {
  Arena a(kAttacker, kDefender, {{{1, 1}, Terrain::Chasm}});
  a.begin();
  const int start = a.heroes[1].health;
  a.step(kNorthSlice);
  check(a.heroes[1].health == start - 4, "chasm rim: 1 raw + chasm damage");
  check(a.heroes[0].mp == 2, "chasm rim: one move point spent");
  check(a.heroes[1].position != kDefender && a.round.board().isPassable(a.heroes[1].position),
        "chasm rim: the defender lands on a free passable hex");
}

// ---- §9.3 What a turn is worth ----

void whatATurnIsWorth(int boulders, int expected) {
  std::vector<Paint> terrain;
  if (boulders == 1)
    terrain = {{{1, 1}, Terrain::Boulder}};
  else if (boulders == 2)
    terrain = kPocket;

  Arena a(kAttacker, kDefender, terrain);
  a.begin();
  const int start = a.heroes[1].health;

  // Play the best turn there is: the better of the (at most two) slices, or
  // the step that closes in
  while (a.heroes[0].mp > 0) {
    const HeroState &hero = a.heroes[0];
    const auto slices = Movement::legalSlices(a.round, hero);
    const auto steps = Movement::legalSteps(a.round, hero);

    if (!slices.empty()) {
      const auto best = std::max_element(slices.begin(), slices.end(), [&](Hex x, Hex y) {
        return Combat::previewSlice(a.round, hero, x).wound <
               Combat::previewSlice(a.round, hero, y).wound;
      });
      a.step(*best);
    } else if (!steps.empty()) {
      const Hex target = a.heroes[1].position;
      a.step(*std::min_element(steps.begin(), steps.end(), [&](Hex x, Hex y) {
        return distance(x, target) < distance(y, target);
      }));
    } else {
      break;
    }
  }

  check(start - a.heroes[1].health == expected,
        "a turn with " + std::to_string(boulders) + " boulder(s) is worth " +
            std::to_string(expected));
}

// ---- §12.3 Parity, and why knockback ignores armour ----

/// Odysseus four hexes away on a clear row that misses the Omphalos
void bowDuel(int achillesOwnTurns, bool heel) {
  Arena a({-4, 1}, {0, 1}, {}, hero(HeroId::Odysseus), hero(HeroId::Achilles));
  a.heroes[1].ownTurnsTaken = achillesOwnTurns;
  a.begin();
  HeroState &achilles = a.heroes[1];
  check(achilles.inHeel() == heel, "bow duel: parity is set up");

  const int start = achilles.health;
  a.ability(achilles.position);

  // Raw 2; the multiplier comes at step 6, after the push was computed from raw
  if (heel)
    check(achilles.health == start - 4 && achilles.position == Hex{2, 1},
          "the bow into Heel is 4 damage and 2 hexes of push");
  else
    check(achilles.health == start && achilles.position == Hex{2, 1},
          "the bow into Ichor is no damage and 2 hexes of push anyway");
}

void theGreatBowSharpensEveryNumberOfTheShot() {
  Arena a({-4, 1}, {0, 1}, {}, hero(HeroId::Odysseus));
  a.heroes[0].addUpgrade(UpgradeId::TheGreatBow);
  a.begin();

  const HeroState &odysseus = a.heroes[0];
  check(odysseus.abilityDamage() == 3 && odysseus.abilityPush() == 3 &&
            odysseus.abilityRange() == 6,
        "The Great Bow: 3 damage, push 3, range 6");

  const int start = a.heroes[1].health;
  a.ability(a.heroes[1].position);
  check(a.heroes[1].health == start - 3 && a.heroes[1].position == Hex{3, 1},
        "The Great Bow: the shot deals 3 and pushes 3");
}

// ---- The order of the pipeline ----

void armourShortensTheWoundButNeverTheShove() {
  Arena plain(kAttacker, kDefender);
  Arena hide(kAttacker, kDefender, {}, dummy(), hero(HeroId::Heracles));
  plain.begin();
  hide.begin();
  plain.step(kNorthSlice);
  hide.step(kNorthSlice);

  check(plain.heroes[1].position == hide.heroes[1].position,
        "armour does not change where the defender ends up");
  check(plain.heroes[1].health == 9 && hide.heroes[1].health == 9,
        "Nemean Hide: the floor of 1 holds");
}

void slamDamageIsCappedRegardlessOfHowBigTheHitWas() {
  const RulesConfig rules;
  Arena a(kAttacker, kDefender, kPocket);
  a.begin();
  for (int i = 0; i < 4; ++i)
    a.heroes[0].addUpgrade(UpgradeId::Might);
  check(a.heroes[0].sliceDamage() == 5, "four Might make a slice of 5");

  const int start = a.heroes[1].health;
  a.step(kNorthSlice);
  check(a.heroes[1].health == start - (5 + rules.slamCap * rules.slamDamage),
        "slam damage is capped");
}

void ironhideStopsSlamsButNotFalls() {
  Arena slam(kAttacker, kDefender, kPocket);
  slam.begin();
  slam.heroes[1].addUpgrade(UpgradeId::Ironhide);
  slam.step(kNorthSlice);
  check(slam.heroes[1].health == 9, "Ironhide: 1 raw, no slam");

  Arena fall(kAttacker, kDefender, {{{1, 1}, Terrain::Chasm}});
  fall.begin();
  fall.heroes[1].addUpgrade(UpgradeId::Ironhide);
  fall.step(kNorthSlice);
  check(fall.heroes[1].health == 6, "Ironhide: falls still hurt");
}

void anchorReducesSlamDamageByShorteningThePush() {
  Arena a(kAttacker, kDefender, kPocket);
  a.begin();
  a.heroes[0].addUpgrade(UpgradeId::Might);  // raw 2, two hexes of push
  a.heroes[1].addUpgrade(UpgradeId::Anchor); // pushed one hex fewer
  const int start = a.heroes[1].health;
  a.step(kNorthSlice);
  check(a.heroes[1].health == start - 3, "Anchor: 2 raw + 1 slam, not 2 + 2");
}

void theOtherHeroStopsAPush() {
  Arena a({3, 0}, {2, 0});
  a.begin();
  check(Movement::legalSlices(a.round, a.heroes[0]).size() == 2,
        "two slices are offered around the defender");
}

void thereAreNeverMoreThanTwoLegalSlices() {
  const RulesConfig rules;
  bool ok = true;
  for (std::uint64_t seed = 0; seed < 60; ++seed) {
    const Board board = MapGenerator::generate(seed, rules).board;
    for (Hex a : board.hexes()) {
      if (!board.isPassable(a))
        continue;
      for (Hex b : a.neighbours()) {
        if (!board.isPassable(b))
          continue;
        std::array<HeroState, 2> heroes{HeroState(0, dummy(), a, rules),
                                        HeroState(1, dummy(), b, rules)};
        RoundState round(board, heroes, 0);
        std::vector<Event> events;
        round.beginTurn(events);
        ok = ok && Movement::legalSlices(round, heroes[0]).size() <= 2;
      }
    }
  }
  check(ok, "there are never more than two legal slices");
}

} // namespace

void runCombatTests() {
  twoDamageInTheOpen();
  fourDamageInAPocket();
  aSingleBoulderIsWorthThreeNotFour();
  samePocketWithOneMightIsEightDamage();
  targetOnAChasmRimIsFourDamageForOneMovePoint();
  whatATurnIsWorth(0, 2);
  whatATurnIsWorth(1, 3);
  whatATurnIsWorth(2, 4);
  bowDuel(1, true);
  bowDuel(2, false);
  theGreatBowSharpensEveryNumberOfTheShot();
  armourShortensTheWoundButNeverTheShove();
  slamDamageIsCappedRegardlessOfHowBigTheHitWas();
  ironhideStopsSlamsButNotFalls();
  anchorReducesSlamDamageByShorteningThePush();
  theOtherHeroStopsAPush();
  thereAreNeverMoreThanTwoLegalSlices();
}
