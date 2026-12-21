#pragma once

#include "rules/Error.hpp"
#include "rules/Event.hpp"
#include "rules/HeroState.hpp"
#include "rules/RoundState.hpp"
#include "rules/RulesConfig.hpp"
#include "rules/Upgrades.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace Game::Rules {

/// Upgrades drawn for one player, of which they take `picks` (§10.1)
struct UpgradeOffer {
  int id;
  int player;
  std::vector<UpgradeId> choices;
  int picks;
  OfferReason reason;
  std::vector<UpgradeId> taken;

  bool satisfied() const { return static_cast<int>(taken.size()) >= picks; }
};

/// A match is first to roundWins round victories (§2.1). What carries across
/// rounds is the upgrades, the initiative order, and whatever the two players
/// have learned about each other.
///
/// The round refers to the heroes kept here, so a MatchState cannot be copied
/// or moved.
class MatchState {
public:
  MatchState(const HeroDefinition &first, const HeroDefinition &second,
             std::uint64_t seed, const RulesConfig &rules = RulesConfig{});
  MatchState(const MatchState &) = delete;
  MatchState &operator=(const MatchState &) = delete;

  const RulesConfig &rules() const { return rules_; }
  std::uint64_t seed() const { return seed_; }

  /// Kept across rounds, so upgrades persist
  std::array<HeroState, 2> &heroes() { return heroes_; }
  const std::array<HeroState, 2> &heroes() const { return heroes_; }

  const std::array<int, 2> &roundsWon() const { return roundsWon_; }
  /// From 1 once the first round has started
  int roundNumber() const { return roundNumber_; }
  /// Who takes the first turn of the next round
  int initiative() const { return initiative_; }

  RoundState *round() { return round_ ? &*round_ : nullptr; }
  const RoundState *round() const { return round_ ? &*round_ : nullptr; }

  bool isOver() const;
  std::optional<int> champion() const;

  /// Offers waiting for a decision, from a round end or a shrine
  const std::vector<UpgradeOffer> &pendingOffers() const { return pendingOffers_; }
  const UpgradeOffer *findOffer(int offerId) const;

  /// A new island and both heroes at full health with every ability ready
  /// (§2.3). The map is generated from a fresh seed every round.
  RoundState &startRound();

  /// Scores the finished round and draws both players' upgrades. No upgrades
  /// after the round that ends the match, and none after a draw (§8, §10.1).
  /// Does nothing unless the round is over.
  const std::vector<UpgradeOffer> &finishRound();

  /// A shrine pays out the moment it is claimed, mid-round (§10.3)
  const UpgradeOffer &shrineOffer(int player);

  /// Takes one upgrade from a pending offer. A choice can be taken only once
  /// from the same offer.
  Error take(int offerId, UpgradeId id);

private:
  UpgradeOffer &addOffer(int player, std::vector<UpgradeId> choices, int picks,
                         OfferReason reason);

  std::uint64_t seed_;
  RulesConfig rules_;
  std::array<HeroState, 2> heroes_;
  std::array<int, 2> roundsWon_{0, 0};
  int roundNumber_ = 0;
  int initiative_ = 0;
  std::optional<RoundState> round_;
  std::vector<UpgradeOffer> pendingOffers_;
  int nextOfferId_ = 1;
};

} // namespace Game::Rules
