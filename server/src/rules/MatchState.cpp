#include "MatchState.hpp"

#include "rules/MapGenerator.hpp"
#include "rules/Random.hpp"

#include <algorithm>
#include <utility>

namespace Game::Rules {

namespace {

UpgradeId takeRandom(Random &rng, std::vector<UpgradeId> &from) {
  const auto i = static_cast<std::size_t>(rng.next(static_cast<int>(from.size())));
  const UpgradeId picked = from[i];
  from.erase(from.begin() + static_cast<std::ptrdiff_t>(i));
  return picked;
}

/// Offers are drawn independently for each player. An upgrade that stacks may
/// be offered again later; any other one leaves the player's pool once taken.
std::vector<UpgradeId> draw(Random &rng, UpgradePool pool, const HeroState &hero,
                            int count) {
  std::vector<UpgradeId> available = availableTo(pool, hero.upgrades());
  std::vector<UpgradeId> drawn;
  while (static_cast<int>(drawn.size()) < count && !available.empty())
    drawn.push_back(takeRandom(rng, available));
  return drawn;
}

/// 2 Common and 2 Greater. The first Greater is always the hero's signature
/// until they own it; the second is drawn from the general Greater pool (§10.1).
std::vector<UpgradeId> loserDraw(Random &rng, const HeroState &hero) {
  std::vector<UpgradeId> choices = draw(rng, UpgradePool::Common, hero, 2);

  const UpgradeId signature = hero.definition().signature;
  std::vector<UpgradeId> greater = availableTo(UpgradePool::Greater, hero.upgrades());

  if (!hero.has(signature) && upgradeDefinition(signature).live)
    choices.push_back(signature);
  else if (!greater.empty())
    choices.push_back(takeRandom(rng, greater));

  if (!greater.empty())
    choices.push_back(takeRandom(rng, greater));

  return choices;
}

} // namespace

MatchState::MatchState(const HeroDefinition &first, const HeroDefinition &second,
                       std::uint64_t seed, const RulesConfig &rules)
    : seed_(seed), rules_(rules),
      heroes_{HeroState(0, first, rules.startA(), rules),
              HeroState(1, second, rules.startB(), rules)} {
  // Picking second is an information advantage, so it is paid for: the player
  // who picked first takes the first turn of round 1 (§2.2)
  initiative_ = 0;
}

bool MatchState::isOver() const { return champion().has_value(); }

std::optional<int> MatchState::champion() const {
  if (roundsWon_[0] >= rules_.roundWins)
    return 0;
  if (roundsWon_[1] >= rules_.roundWins)
    return 1;
  return std::nullopt;
}

const UpgradeOffer *MatchState::findOffer(int offerId) const {
  for (const UpgradeOffer &o : pendingOffers_)
    if (o.id == offerId)
      return &o;
  return nullptr;
}

RoundState &MatchState::startRound() {
  ++roundNumber_;
  const std::uint64_t seed =
      mixSeed({seed_, static_cast<std::uint64_t>(roundNumber_)});

  Board board = MapGenerator::generate(seed, rules_).board;
  heroes_[0].resetForRound(rules_.startA());
  heroes_[1].resetForRound(rules_.startB());

  round_.emplace(std::move(board), heroes_, initiative_);
  return *round_;
}

const std::vector<UpgradeOffer> &MatchState::finishRound() {
  if (!round_ || !round_->isOver())
    return pendingOffers_;

  pendingOffers_.clear();

  // A draw awards nothing, and the round is replayed on a fresh map
  if (round_->endReason() == RoundEndReason::Draw || !round_->winner())
    return pendingOffers_;

  const int winner = *round_->winner();
  const int loser = 1 - winner;
  ++roundsWon_[winner];

  // Whoever lost the previous round moves first (§2.3)
  initiative_ = loser;

  if (isOver())
    return pendingOffers_;

  Random rng(mixSeed({seed_, static_cast<std::uint64_t>(roundNumber_), 0x0FFE}));

  addOffer(winner, draw(rng, UpgradePool::Common, heroes_[winner], rules_.koWinOffers),
           rules_.koWinPicks, OfferReason::RoundWon);
  addOffer(loser, loserDraw(rng, heroes_[loser]), rules_.koLossPicks,
           OfferReason::KnockedOut);
  return pendingOffers_;
}

const UpgradeOffer &MatchState::shrineOffer(int player) {
  player &= 1;
  Random rng(mixSeed({seed_, static_cast<std::uint64_t>(roundNumber_),
                      static_cast<std::uint64_t>(player), 0x5417}));
  return addOffer(player,
                  draw(rng, UpgradePool::Common, heroes_[player], rules_.shrineOffers),
                  rules_.shrinePicks, OfferReason::Shrine);
}

UpgradeOffer &MatchState::addOffer(int player, std::vector<UpgradeId> choices,
                                   int picks, OfferReason reason) {
  // An offer can never ask for more picks than it has choices
  picks = std::min(picks, static_cast<int>(choices.size()));
  pendingOffers_.push_back(
      UpgradeOffer{nextOfferId_++, player, std::move(choices), picks, reason, {}});
  return pendingOffers_.back();
}

Error MatchState::take(int offerId, UpgradeId id) {
  const auto it = std::find_if(pendingOffers_.begin(), pendingOffers_.end(),
                               [offerId](const UpgradeOffer &o) { return o.id == offerId; });
  if (it == pendingOffers_.end())
    return Error::UnknownOffer;
  UpgradeOffer &offer = *it;
  if (offer.satisfied())
    return Error::OfferClosed;

  const bool offered =
      std::find(offer.choices.begin(), offer.choices.end(), id) != offer.choices.end();
  const bool alreadyTaken =
      std::find(offer.taken.begin(), offer.taken.end(), id) != offer.taken.end();
  if (!offered || alreadyTaken)
    return Error::NotOffered;

  offer.taken.push_back(id);
  heroes_[offer.player].addUpgrade(id);

  if (offer.satisfied())
    pendingOffers_.erase(it);
  return Error::None;
}

} // namespace Game::Rules
