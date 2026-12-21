// Match structure (§2), the upgrade phase (§10.1) and the catalogs (C# tests/MatchTests.cs)

#include "Arena.hpp"
#include "Check.hpp"

#include "rules/MatchState.hpp"
#include "rules/abilities/Ability.hpp"

#include <algorithm>
#include <set>
#include <string>

using namespace test;

namespace {

/// Achilles against Odysseus, seed 7. MatchState cannot be moved, but a
/// returned temporary is built in place (guaranteed copy elision).
MatchState newMatch() {
  return MatchState(hero(HeroId::Achilles), hero(HeroId::Odysseus), 7);
}

/// Ends the current round with the given winner, without fighting it
void concede(MatchState &match, int winner) {
  RoundState &round = *match.round();
  std::vector<Event> events;
  round.beginTurn(events);
  round.heroes()[1 - winner].health = 0;
  round.endRound(winner, RoundEndReason::Knockout, events);
}

void takeAllOffers(MatchState &match) {
  std::vector<int> ids;
  for (const UpgradeOffer &o : match.pendingOffers())
    ids.push_back(o.id);
  for (int id : ids)
    while (const UpgradeOffer *o = match.findOffer(id))
      if (match.take(id, o->choices[o->taken.size()]) != Error::None)
        break;
}

void aMatchIsFirstToThreeRoundVictories() {
  MatchState match = newMatch();
  for (int i = 0; i < 3; ++i) {
    match.startRound();
    concede(match, 0);
    match.finishRound();
    takeAllOffers(match);
  }
  check(match.isOver() && match.champion() == 0 && match.roundsWon()[0] == 3,
        "a match is first to three round victories");
}

void thePlayerWhoLostMovesFirst() {
  MatchState match = newMatch();
  check(match.initiative() == 0, "round 1: whoever picked first moves first");
  match.startRound();
  concede(match, 0);
  match.finishRound();
  check(match.initiative() == 1, "the loser of a round takes the initiative");
  const RoundState &round = match.startRound();
  check(round.firstPlayer() == 1 && round.active() == 1, "and moves first in the next round");
}

void upgradesCarryOverButHealthAndCooldownsDoNot() {
  MatchState match = newMatch();
  RoundState &round = match.startRound();
  std::vector<Event> events;
  round.beginTurn(events);
  match.heroes()[0].addUpgrade(UpgradeId::Vigor);
  match.heroes()[0].health -= 5;
  match.heroes()[0].cooldownRemaining = 3;

  concede(match, 0);
  match.finishRound();
  takeAllOffers(match);
  match.startRound();

  const HeroState &h = match.heroes()[0];
  check(h.has(UpgradeId::Vigor) && h.maxHealth() == 13, "upgrades and max health carry over");
  check(h.health == h.maxHealth() && h.cooldownRemaining == 0 && h.ownTurnsTaken == 0,
        "health, cooldowns and turn counts do not");
}

void theKnockedOutPlayerIsOfferedMore() {
  const RulesConfig rules;
  MatchState match = newMatch();
  match.startRound();
  concede(match, 0);
  const auto offers = match.finishRound();

  const UpgradeOffer *winner = nullptr;
  const UpgradeOffer *loser = nullptr;
  for (const UpgradeOffer &o : offers)
    (o.player == 0 ? winner : loser) = &o;
  check(offers.size() == 2 && winner && loser, "both players get an offer");
  if (!winner || !loser)
    return;

  bool allCommon = true;
  for (UpgradeId id : winner->choices)
    allCommon = allCommon && upgradeDefinition(id).pool == UpgradePool::Common;
  check(static_cast<int>(winner->choices.size()) == rules.koWinOffers &&
            winner->picks == rules.koWinPicks && allCommon && winner->reason == OfferReason::RoundWon,
        "the winner takes 1 of 3 Common");

  int common = 0;
  int higher = 0;
  for (UpgradeId id : loser->choices)
    (upgradeDefinition(id).pool == UpgradePool::Common ? common : higher)++;
  check(static_cast<int>(loser->choices.size()) == rules.koLossOffers &&
            loser->picks == rules.koLossPicks && common == 2 && higher == 2,
        "the loser takes 2 of 2 Common and 2 Greater");

  const UpgradeId signature = match.heroes()[1].definition().signature;
  check(std::find(loser->choices.begin(), loser->choices.end(), signature) !=
            loser->choices.end(),
        "the first Greater is the hero's signature until they own it");
}

void thereIsNoUpgradePhaseAfterTheLastRound() {
  MatchState match = newMatch();
  for (int i = 0; i < 2; ++i) {
    match.startRound();
    concede(match, 0);
    match.finishRound();
    takeAllOffers(match);
  }
  match.startRound();
  concede(match, 0);
  check(match.finishRound().empty() && match.isOver(),
        "no upgrades after the round that ends the match");
}

void aDrawAwardsNothingAndKeepsTheInitiative() {
  MatchState match = newMatch();
  RoundState &round = match.startRound();
  std::vector<Event> events;
  round.endRound(std::nullopt, RoundEndReason::Draw, events);
  check(match.finishRound().empty() && match.roundsWon() == std::array<int, 2>{0, 0} &&
            match.initiative() == 0,
        "a draw awards nothing and keeps the initiative");
}

void anOfferChoiceCanOnlyBeTakenOnce() {
  MatchState match = newMatch();
  match.startRound();
  concede(match, 0);
  match.finishRound();

  const UpgradeOffer *loser = nullptr;
  for (const UpgradeOffer &o : match.pendingOffers())
    if (o.player == 1)
      loser = &o;
  if (!loser) {
    check(false, "the loser has an offer");
    return;
  }
  const int id = loser->id;
  const UpgradeId first = loser->choices[0];
  check(match.take(id, first) == Error::None, "taking a choice works");
  check(match.take(id, first) == Error::NotOffered, "the same choice cannot be taken twice");
  check(match.take(id, UpgradeId::TheDescent) == Error::NotOffered,
        "an upgrade outside the offer cannot be taken");
  check(match.take(999, UpgradeId::Vigor) == Error::UnknownOffer, "unknown offers are refused");
}

void nonStackingUpgradesLeaveThePoolOnceTaken() {
  HeroState h(0, hero(HeroId::Ajax), Hex{});
  h.addUpgrade(UpgradeId::Ironhide);
  h.addUpgrade(UpgradeId::Vigor);
  const auto available = availableTo(UpgradePool::Common, h.upgrades());
  const auto has = [&](UpgradeId id) {
    return std::find(available.begin(), available.end(), id) != available.end();
  };
  check(!has(UpgradeId::Ironhide) && has(UpgradeId::Vigor),
        "upgrades that do not stack leave the pool once taken");

  const auto greater = availableTo(UpgradePool::Greater, {});
  check(std::find(greater.begin(), greater.end(), UpgradeId::Echo) == greater.end(),
        "upgrades that are not implemented are never offered");
}

/// The same seed gives the same island on every run and every machine. Pinning
/// the terrain catches nondeterminism sneaking in (iteration over an unordered
/// container, an uninitialised value).
void aMatchSeedGivesTheSameIslandEverywhere() {
  MatchState match(hero(HeroId::Achilles), hero(HeroId::Odysseus), 0);
  const Board &board = match.startRound().board();
  std::string fingerprint;
  for (Hex h : board.hexes())
    fingerprint += static_cast<char>('0' + static_cast<int>(board.at(h)));
  check(fingerprint == "0120000110010410021000032222305032222300001200140100110000210",
        "the island of seed 0 is pinned (got " + fingerprint + ")");
}

void catalogs() {
  std::set<UpgradeId> signatures;
  bool allSignature = true;
  for (const HeroDefinition &h : heroCatalog()) {
    signatures.insert(h.signature);
    allSignature = allSignature && upgradeDefinition(h.signature).pool == UpgradePool::Signature;
  }
  check(signatures.size() == heroCatalog().size() && allSignature &&
            upgradePool(UpgradePool::Signature).size() == heroCatalog().size(),
        "every hero has a distinct signature in the signature pool");

  const auto playable = playableHeroes();
  bool wired = playable.size() >= 2;
  for (HeroId id : playable)
    wired = wired && isImplemented(heroDefinition(id));
  check(wired, "every playable hero has an implemented ability");

  check(upgradePool(UpgradePool::Common).size() == 10 &&
            upgradePool(UpgradePool::Greater).size() == 6 && heroCatalog().size() == 8,
        "every upgrade and hero from the GDD is catalogued");

  bool indexed = true;
  for (std::size_t i = 0; i < heroCatalog().size(); ++i)
    indexed = indexed && static_cast<std::size_t>(heroCatalog()[i].id) == i &&
              findHero(heroCatalog()[i].key) == heroCatalog()[i].id;
  for (std::size_t i = 0; i < upgradeCatalog().size(); ++i)
    indexed = indexed && static_cast<std::size_t>(upgradeCatalog()[i].id) == i &&
              findUpgrade(upgradeCatalog()[i].key) == upgradeCatalog()[i].id;
  check(indexed && !findHero("zeus") && !findUpgrade(""),
        "catalog ids match their index and keys look them up");
}

} // namespace

void runMatchStateTests() {
  aMatchIsFirstToThreeRoundVictories();
  thePlayerWhoLostMovesFirst();
  upgradesCarryOverButHealthAndCooldownsDoNot();
  theKnockedOutPlayerIsOfferedMore();
  thereIsNoUpgradePhaseAfterTheLastRound();
  aDrawAwardsNothingAndKeepsTheInitiative();
  anOfferChoiceCanOnlyBeTakenOnce();
  nonStackingUpgradesLeaveThePoolOnceTaken();
  aMatchSeedGivesTheSameIslandEverywhere();
  catalogs();
}
