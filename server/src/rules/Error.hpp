#pragma once

#include <cstdint>

namespace Game::Rules {

/// Why the rules refused an action. A refused action never changes the state.
/// The names follow the protocol codes (§12.3), so the network layer can map
/// them one to one.
enum class Error : std::uint8_t {
  None,

  WrongPhase,  // the action is not allowed in this phase of the match (BAD_STATE)
  NotYourTurn, // another seat is to act or pick
  RoundOver,   // the round has already ended

  HeroUnavailable, // picked a hero that was not offered

  OfferPending,  // a shrine offer must be closed first
  UnknownOffer,  // no such offer for this player
  OfferClosed,   // the offer was already fully taken (a refusal, not a strike)
  NotOffered,    // the upgrade is not in the offer, or was already taken from it

  IllegalStep,
  IllegalPhase,
  AbilityUnavailable, // cooldown, already used this turn, or cannot be used now
  IllegalTarget,
};

} // namespace Game::Rules
