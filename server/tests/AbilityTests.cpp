// Winged Sandals, Gorgon's Gaze and the Herculean Throw (C# tests/WingedSandalsTests.cs,
// GorgonsGazeTests.cs, HerculeanThrowTests.cs)

#include "Arena.hpp"
#include "Check.hpp"

#include "rules/Movement.hpp"
#include "rules/abilities/Abilities.hpp"

#include <set>

using namespace test;

namespace {

// ---- Winged Sandals ----
// Staged on the r = 2 row, clear of the Omphalos; the enemy waits far away

namespace sandals {

const Hex kPerseus{-3, 2};
const Hex kBoulder{-2, 2};
const Hex kBeyond{-1, 2};
const Hex kFarAway{3, -2};

/// Arena with a boulder between Perseus and kBeyond, his turn begun
struct Stage : Arena {
  explicit Stage(std::vector<Paint> extra = {}, const HeroDefinition &who = hero(HeroId::Perseus),
                 Hex perseusAt = kPerseus, Hex enemyAt = kFarAway)
      : Arena(perseusAt, enemyAt, withBoulder(std::move(extra)), who) {
    begin();
  }

  static std::vector<Paint> withBoulder(std::vector<Paint> extra) {
    extra.insert(extra.begin(), Paint{kBoulder, Terrain::Boulder});
    return extra;
  }
};

void run() {
  {
    Stage s({{{-3, 1}, Terrain::Scree}});
    check(Movement::stepCost(s.round.board(), s.heroes[0], {-3, 1}) == 1,
          "sandals: scree costs Perseus 1");
  }
  {
    Stage s;
    const int mp = s.heroes[0].mp;
    check(Movement::canPhase(s.round, s.heroes[0], kBeyond), "sandals: may pass the boulder");
    const auto events = s.phase(kBeyond);
    check(s.heroes[0].position == kBeyond && s.heroes[0].mp == mp - 2 &&
              events == std::vector<Event>{Phased{0, kPerseus, kBoulder, kBeyond, 2}},
          "sandals: Perseus passes through a boulder for 2");
  }
  {
    Stage s({{kBeyond, Terrain::Scree}});
    check(Movement::phaseCost(s.round.board(), s.heroes[0], kBeyond) == 2,
          "sandals: landing on scree costs two (he pays 1 for scree)");
  }
  {
    Stage s({}, hero(HeroId::Perseus), {-1, 0});
    check(Movement::canPhase(s.round, s.heroes[0], {1, 0}),
          "sandals: the Omphalos counts as a boulder");
  }
  {
    Stage s({{{0, 2}, Terrain::Boulder}});
    s.phase(kBeyond);
    check(!Movement::canPhase(s.round, s.heroes[0], {1, 2}), "sandals: only once per turn");
    s.phase({1, 2});
    check(s.lastError == Error::IllegalPhase, "sandals: a second pass is refused");
  }
  {
    Stage s({{{0, 2}, Terrain::Boulder}});
    s.phase(kBeyond);
    s.end();
    s.begin();
    s.end();
    s.begin();
    check(Movement::canPhase(s.round, s.heroes[0], {1, 2}), "sandals: they recover next turn");
  }
  for (Terrain landing : {Terrain::Boulder, Terrain::Chasm}) {
    Stage s({{kBeyond, landing}});
    check(!Movement::canPhase(s.round, s.heroes[0], kBeyond),
          "sandals: no landing on impassable ground");
  }
  {
    Stage s({}, hero(HeroId::Perseus), kPerseus, kBeyond);
    check(!Movement::canPhase(s.round, s.heroes[0], kBeyond), "sandals: no landing on the enemy");
  }
  {
    Stage s;
    check(!Movement::canPhase(s.round, s.heroes[0], {-1, 1}), "sandals: only straight through");
  }
  {
    Stage s({}, hero(HeroId::Perseus), {-3, 3});
    check(!Movement::canPhase(s.round, s.heroes[0], {-1, 3}),
          "sandals: not through open ground");
  }
  {
    Stage s;
    s.heroes[0].mp = 1;
    check(!Movement::canPhase(s.round, s.heroes[0], kBeyond),
          "sandals: not without the move points");
  }
  {
    Stage s({}, dummy());
    check(!Movement::canPhase(s.round, s.heroes[0], kBeyond), "sandals: only Perseus has them");
  }
  {
    // Detours walled off, so the pass is the cheap way east
    Stage s({{{-2, 1}, Terrain::Boulder}, {{-3, 3}, Terrain::Boulder}});
    const auto reach = Movement::reachable(s.round, s.heroes[0]);
    check(reach.count(kBeyond) && reach.at(kBeyond) == 2 && reach.count({0, 2}) &&
              reach.at({0, 2}) == 3,
          "sandals: reachable includes the pass and what lies beyond");
  }
  {
    Stage s({{{0, 2}, Terrain::Boulder}});
    s.phase(kBeyond);
    const auto reach = Movement::reachable(s.round, s.heroes[0]);
    check(!reach.count({1, 2}) || reach.at({1, 2}) > 2,
          "sandals: reachable drops the pass once it is spent");
  }
}

} // namespace sandals

// ---- Gorgon's Gaze ----
// Staged on the r = 2 row, so the line between them misses the Omphalos

namespace gaze {

const Hex kPerseus{-1, 2};
const Hex kVictim{1, 2};

struct Gaze : Arena {
  explicit Gaze(Hex victimAt = kVictim, std::vector<Paint> terrain = {},
                const HeroDefinition &victim = dummy())
      : Arena(kPerseus, victimAt, terrain, hero(HeroId::Perseus), victim) {
    begin();
  }
  std::vector<Hex> targets() { return GorgonsGaze{}.targets(round, heroes[0]); }
};

/// Perseus gazes, ends his turn, and the victim's turn begins
struct HandedOver : Gaze {
  explicit HandedOver(const HeroDefinition &victim = dummy()) : Gaze(kVictim, {}, victim) {
    ability(kVictim);
    passTurn();
  }
};

void run() {
  check(abilityFor(hero(HeroId::Perseus)).id() == GorgonsGaze::kId,
        "gaze: Perseus is wired to the gaze");

  check(Gaze().targets() == std::vector<Hex>{kVictim},
        "gaze: the only target is the enemy in range and sight");
  check(Gaze({3, 2}).targets().empty(), "gaze: no target beyond range");
  check(Gaze(kVictim, {{{0, 2}, Terrain::Boulder}}).targets().empty(),
        "gaze: no target without line of sight");
  {
    Gaze g;
    g.heroes[0].cooldownRemaining = 2;
    check(g.targets().empty(), "gaze: no target on cooldown");
  }
  {
    Gaze g;
    const int health = g.heroes[1].health;
    const auto events = g.ability(kVictim);
    check(g.heroes[1].health == health && g.heroes[1].position == kVictim,
          "gaze: no damage and no push");
    check(hasEvent(events, Petrified{1}), "gaze: the petrification is announced");
  }
  {
    // Turn 2 also carries the Second's Step; the gaze must outweigh it
    HandedOver h;
    check(h.round.active() == 1 && h.heroes[1].mp == 0,
          "gaze: the victim has zero move points next turn");
  }
  {
    HandedOver h(hero(HeroId::Odysseus));
    const auto events = h.ability(kPerseus);
    check(hasEvent<AbilityUsed>(events), "gaze: the victim may still use their ability");
  }
  {
    HandedOver h;
    h.passTurn(); // Perseus
    h.passTurn(); // the victim again
    check(h.heroes[1].mp == h.heroes[1].mpPerTurn(), "gaze: petrification lasts one turn");
  }
  {
    Gaze g;
    g.ability(kVictim);
    g.heroes[1].resetForRound(kVictim);
    check(!g.heroes[1].affectedByGorgonsGaze, "gaze: a pending gaze ends with the round");
  }

  // The Averted Eye
  {
    const Hex far{-1, -2};
    check(distance(kPerseus, far) == 4, "averted eye: the far hex is 4 away");
    check(Gaze(far).targets().empty(), "averted eye: the plain gaze does not reach 4");
    Gaze g(far);
    g.heroes[0].addUpgrade(UpgradeId::TheAvertedEye);
    check(g.targets() == std::vector<Hex>{far}, "averted eye: reaches 4");
  }
  {
    Gaze g;
    g.heroes[0].addUpgrade(UpgradeId::TheAvertedEye);
    const int health = g.heroes[1].health;
    const auto events = g.ability(kVictim);
    check(g.heroes[1].health == health - 1 && g.heroes[1].position == kVictim &&
              !hasEvent<Pushed>(events) && g.heroes[1].affectedByGorgonsGaze,
          "averted eye: deals 1 and still does not push");
  }
  {
    Gaze g(kVictim, {{{2, 2}, Terrain::Boulder}});
    g.heroes[0].addUpgrade(UpgradeId::TheAvertedEye);
    const int health = g.heroes[1].health;
    const auto events = g.ability(kVictim);
    check(g.heroes[1].health == health - 1 && !hasEvent<Slammed>(events),
          "averted eye: never slams");
  }
  {
    Gaze g;
    g.heroes[0].addUpgrade(UpgradeId::Wrath);
    const int health = g.heroes[1].health;
    g.ability(kVictim);
    check(g.heroes[1].health == health - 1 && g.heroes[1].position == kVictim,
          "gaze: Wrath gives it damage but no push");
  }
}

} // namespace gaze

// ---- Herculean Throw ----
// Staged on the r = 2 row, so a throw east misses the Omphalos

namespace throwing {

const Hex kHeracles{-3, 2};
const Hex kVictim{-2, 2};
const Hex kEast = kDirections[0];

struct Throw : Arena {
  explicit Throw(std::vector<Paint> terrain = {}, const HeroDefinition &victim = dummy())
      : Arena(kHeracles, kVictim, terrain, hero(HeroId::Heracles), victim) {
    begin();
  }
  std::set<Hex> targets() {
    const auto t = HerculeanThrow{}.targets(round, heroes[0]);
    return {t.begin(), t.end()};
  }
};

void run() {
  {
    const std::set<Hex> expected{
        {-1, 2}, {0, 2},  {1, 2},             // E: open, full reach
        {-1, 1}, {0, 0},                      // NE: the Omphalos stops it and may be picked
        {-2, 1}, {-2, 0}, {-2, -1},           // NW: open, full reach
        kHeracles,                            // W: straight back into Heracles
        {-3, 3}, {-4, 4},                     // SW: the board edge, off-board is no target
        {-2, 3}, {-2, 4},                     // SE: likewise
    };
    check(Throw().targets() == expected, "throw: the targets are the six lines out of the enemy");
  }
  {
    Arena a(kHeracles, {0, 2}, {}, hero(HeroId::Heracles));
    a.begin();
    check(!HerculeanThrow{}.canUse(a.round, a.heroes[0]) &&
              HerculeanThrow{}.targets(a.round, a.heroes[0]).empty(),
          "throw: no grab without adjacency");
  }
  {
    const auto t = Throw({{{0, 2}, Terrain::Chasm}}).targets();
    check(t.count({0, 2}) && !t.count({1, 2}), "throw: a line stops at a chasm");
  }
  {
    Throw th;
    th.heroes[1].addUpgrade(UpgradeId::Anchor);
    const auto t = th.targets();
    check(t.count({0, 2}) && !t.count({1, 2}), "throw: Anchor shortens it, the targets too");
  }
  {
    const auto t = Throw({}, hero(HeroId::Ajax)).targets();
    bool allOne = t.size() == 6;
    for (Hex h : t)
      allOne = allOne && distance(kVictim, h) == 1;
    check(allOne, "throw: Tower Shield only ever offers one hex");
  }

  const auto thrown = [](std::vector<Paint> terrain, Hex target, Hex expectedAt,
                         int expectedDamage, const char *what) {
    Throw th(std::move(terrain));
    const int start = th.heroes[1].health;
    th.ability(target);
    check(th.lastError == Error::None && th.heroes[1].position == expectedAt &&
              th.heroes[1].health == start - expectedDamage,
          what);
  };
  thrown({}, {0, 2}, {0, 2}, 1, "throw: an open throw lands exactly where chosen");
  thrown({}, {1, 2}, {1, 2}, 1, "throw: a full throw travels three hexes");
  thrown({{{1, 2}, Terrain::Boulder}}, {0, 2}, {0, 2}, 2,
         "throw: landing in front of a boulder throws at full strength");
  thrown({{{0, 2}, Terrain::Boulder}}, {0, 2}, {-1, 2}, 3,
         "throw: picking the boulder itself is the same throw");
  thrown({{kVictim + kEast, Terrain::Boulder}}, kVictim + kEast, kVictim, 3,
         "throw: an enemy against a wall is thrown into it");
  {
    Throw th;
    const int start = th.heroes[1].health;
    th.ability(kHeracles);
    check(th.heroes[1].position == kVictim && th.heroes[1].health == start - 3 &&
              th.heroes[0].position == kHeracles,
          "throw: the enemy can be thrown into Heracles himself");
  }
  {
    Throw th({{{0, 2}, Terrain::Chasm}});
    const int start = th.heroes[1].health;
    th.ability({0, 2});
    check(th.heroes[1].health == start - 1 - th.round.rules().chasmDamage &&
              th.heroes[1].position != Hex{0, 2},
          "throw: a throw into a chasm is a fall");
  }
  {
    Throw th;
    th.ability({1, 2});
    check(th.heroes[0].cooldownRemaining == 4 &&
              !HerculeanThrow{}.canUse(th.round, th.heroes[0]),
          "throw: goes on cooldown");
  }

  // The Twelve Labours. The r = 1 row is long enough for five hexes and misses
  // the Omphalos.
  {
    Arena a({-4, 1}, {-3, 1}, {}, hero(HeroId::Heracles));
    a.heroes[0].addUpgrade(UpgradeId::TheTwelveLabours);
    a.begin();
    check(a.heroes[0].abilityDamage() == 2 && a.heroes[0].abilityPush() == 5,
          "twelve labours: deals 2, reaches 5");
    const int start = a.heroes[1].health;
    a.ability({2, 1});
    check(a.heroes[1].position == Hex{2, 1} && a.heroes[1].health == start - 2,
          "twelve labours: throws five hexes for two");
  }
  {
    Arena a({-4, 1}, {-3, 1}, {}, hero(HeroId::Heracles));
    a.heroes[0].addUpgrade(UpgradeId::TheTwelveLabours);
    a.begin();
    a.ability({-2, 1}); // one hex with 2 raw damage, so extraPush goes negative
    check(a.heroes[1].position == Hex{-2, 1}, "twelve labours: can still throw short");
  }
}

} // namespace throwing

// ---- Myrmidon Charge and the Bow (no C# tests, the basics only) ----

void chargeAndBow() {
  {
    // Achilles four hexes west of the enemy on the r = 1 row
    Arena a({-4, 1}, {0, 1}, {}, hero(HeroId::Achilles));
    a.begin();
    const auto targets = MyrmidonCharge{}.targets(a.round, a.heroes[0]);
    const bool hasStrike = std::find(targets.begin(), targets.end(), Hex{-1, 1}) != targets.end();
    check(hasStrike, "charge: the hex before the enemy is a target");

    const int start = a.heroes[1].health;
    const int mp = a.heroes[0].mp;
    a.ability({-1, 1});
    // The dummy has no parity, so the 2 damage is not doubled or zeroed
    check(a.heroes[0].position == Hex{-1, 1} && a.heroes[1].position == Hex{2, 1} &&
              a.heroes[1].health == start - 2 && a.heroes[0].mp == mp,
          "charge: dashes free of move points, deals 2 and pushes 2");
  }
  {
    Arena a({-4, 1}, {0, 1}, {}, hero(HeroId::Achilles));
    a.begin();
    const int start = a.heroes[1].health;
    a.ability({-2, 1});
    check(a.heroes[0].position == Hex{-2, 1} && a.heroes[1].health == start,
          "charge: a dash short of the enemy strikes nothing");
  }
  {
    Arena a({-4, 1}, {0, 1}, {{{-2, 1}, Terrain::Boulder}}, hero(HeroId::Achilles));
    a.begin();
    const auto targets = MyrmidonCharge{}.targets(a.round, a.heroes[0]);
    check(std::find(targets.begin(), targets.end(), Hex{-1, 1}) == targets.end(),
          "charge: the path must be clear");
  }
  {
    Arena a({-4, 1}, {1, 1}, {}, hero(HeroId::Odysseus));
    a.begin();
    check(BowOfIthaca{}.targets(a.round, a.heroes[0]).empty(), "bow: no target beyond range 4");
  }
  {
    Arena a({-4, 1}, {0, 1}, {}, hero(HeroId::Odysseus));
    a.begin();
    a.ability({0, 1});
    a.ability({2, 1});
    check(a.lastError == Error::AbilityUnavailable, "bow: one ability per turn");
  }
}

} // namespace

void runAbilityTests() {
  sandals::run();
  gaze::run();
  throwing::run();
  chargeAndBow();
}
