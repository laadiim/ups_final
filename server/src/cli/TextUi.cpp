#include "TextUi.hpp"

#include "rules/Movement.hpp"
#include "rules/Terrain.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <istream>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <string_view>
#include <type_traits>

namespace Game::Cli {

using namespace Game::Rules;

namespace {

// ---- Parsing ----

std::string lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return s;
}

std::vector<std::string> words(const std::string &line) {
  std::istringstream in(line);
  std::vector<std::string> result;
  for (std::string w; in >> w;)
    result.push_back(lower(w));
  return result;
}

std::optional<int> parseInt(std::string_view s) {
  int value = 0;
  const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
  if (ec != std::errc{} || end != s.data() + s.size())
    return std::nullopt;
  return value;
}

/// "q,r", possibly split over several words ("2, -1")
std::optional<Hex> parseHex(const std::vector<std::string> &args) {
  std::string joined;
  for (const std::string &a : args)
    joined += a;
  const auto comma = joined.find(',');
  if (comma == std::string::npos)
    return std::nullopt;
  const auto q = parseInt(std::string_view(joined).substr(0, comma));
  const auto r = parseInt(std::string_view(joined).substr(comma + 1));
  if (!q || !r)
    return std::nullopt;
  return Hex{*q, *r};
}

// ---- Names ----

/// What the server will answer: FAIL for a refusal that is not the client's
/// fault, ERROR (a strike) for everything else (protocol §12.3)
std::string errorReply(Error e) {
  switch (e) {
  case Error::None:
    return "OK";
  case Error::WrongPhase:
    return "ERROR BAD_STATE: not allowed in this phase of the match";
  case Error::NotYourTurn:
    return "ERROR NOT_YOUR_TURN: another player is to act";
  case Error::RoundOver:
    return "ERROR ROUND_OVER: the round has ended";
  case Error::HeroUnavailable:
    return "ERROR HERO_UNAVAILABLE: that hero is not offered";
  case Error::OfferPending:
    return "ERROR OFFER_PENDING: take your shrine upgrade first";
  case Error::UnknownOffer:
    return "ERROR UNKNOWN_OFFER: no such offer for this player";
  case Error::OfferClosed:
    return "FAIL OFFER_CLOSED: that offer is already taken";
  case Error::NotOffered:
    return "ERROR NOT_OFFERED: not in the offer, or already taken from it";
  case Error::IllegalStep:
    return "ERROR ILLEGAL_STEP: not a legal step (see 'options')";
  case Error::IllegalPhase:
    return "ERROR ILLEGAL_PHASE: no pass through a boulder to there";
  case Error::AbilityUnavailable:
    return "ERROR ABILITY_UNAVAILABLE: on cooldown, used already, or not usable now";
  case Error::IllegalTarget:
    return "ERROR ILLEGAL_TARGET: not a target of the ability";
  }
  return "ERROR";
}

std::string_view offerReason(OfferReason r) {
  switch (r) {
  case OfferReason::Shrine:
    return "shrine claimed";
  case OfferReason::RoundWon:
    return "round won";
  case OfferReason::KnockedOut:
    return "round lost";
  }
  return "";
}

std::string_view roundEndReason(RoundEndReason r) {
  switch (r) {
  case RoundEndReason::Knockout:
    return "knockout";
  case RoundEndReason::Deadline:
    return "more health at the deadline";
  case RoundEndReason::Draw:
    return "draw";
  }
  return "";
}

std::string hexes(const std::vector<Hex> &list) {
  if (list.empty())
    return "-";
  std::string s;
  for (Hex h : list)
    s += (s.empty() ? "" : " ") + h.toString();
  return s;
}

std::string upgradeNames(const std::vector<UpgradeId> &ids) {
  if (ids.empty())
    return "-";
  std::string s;
  for (UpgradeId id : ids)
    s += (s.empty() ? "" : ", ") + std::string(upgradeDefinition(id).key);
  return s;
}

/// Three characters for a hex of the board
std::string_view cellText(Terrain t, std::optional<int> shrineClaimant) {
  switch (t) {
  case Terrain::Open:
    return " . ";
  case Terrain::Scree:
    return ":::";
  case Terrain::Boulder:
    return "###";
  case Terrain::Chasm:
    return "~~~";
  case Terrain::Shrine:
    return shrineClaimant ? " s " : " $ ";
  case Terrain::Omphalos:
    return "(O)";
  }
  return " ? ";
}

std::optional<HeroId> findHeroByName(const std::string &spec,
                                     const std::vector<HeroId> &offered) {
  if (const auto n = parseInt(spec); n && *n >= 1 && *n <= static_cast<int>(offered.size()))
    return offered[static_cast<std::size_t>(*n - 1)];
  for (const HeroDefinition &h : heroCatalog())
    if (spec == h.key || spec == lower(std::string(h.name)))
      return h.id;
  return std::nullopt;
}

std::optional<UpgradeId> findUpgradeBySpec(const std::string &spec, const UpgradeOffer *offer) {
  if (const auto n = parseInt(spec); n && offer && *n >= 1 &&
                                     *n <= static_cast<int>(offer->choices.size()))
    return offer->choices[static_cast<std::size_t>(*n - 1)];
  return findUpgrade(spec);
}

} // namespace

TextUi::TextUi(std::uint64_t seed, std::istream &in, std::ostream &out, bool echo)
    : match_(seed), seed_(seed), in_(in), out_(out), echo_(echo) {}

void TextUi::run() {
  out_ << "Agon text client, seed " << seed_ << ". Type 'help' for the commands.\n\n";
  printSituation();

  std::string line;
  while (match_.phase() != MatchPhase::Over) {
    printPrompt();
    if (!std::getline(in_, line)) {
      out_ << '\n';
      return;
    }
    if (echo_)
      out_ << line << '\n';
    if (!handle(line))
      return;
  }
}

// ---- Commands ----

bool TextUi::handle(const std::string &line) {
  std::vector<std::string> w = words(line);
  if (w.empty())
    return true;

  // "p0 ..." / "p1 ..." acts as that player, to try moves out of turn
  std::optional<int> seat;
  if (w[0] == "p0" || w[0] == "p1") {
    seat = w[0][1] - '0';
    w.erase(w.begin());
    if (w.empty()) {
      out_ << "p0 and p1 must be followed by a command\n";
      return true;
    }
  }
  const int actor = seat.value_or(match_.seatToAct().value_or(0));
  const std::string cmd = w[0];
  const std::vector<std::string> args(w.begin() + 1, w.end());

  if (cmd == "quit" || cmd == "exit" || cmd == "q")
    return false;
  if (cmd == "help" || cmd == "h" || cmd == "?") {
    printHelp();
  } else if (cmd == "board" || cmd == "b") {
    printSituation();
  } else if (cmd == "options" || cmd == "o") {
    printChoices(actor);
  } else if (cmd == "heroes" || cmd == "info" || cmd == "i") {
    printHeroes();
  } else if (cmd == "reach" || cmd == "r") {
    printReachable();
  } else if (cmd == "end" || cmd == "e") {
    apply(actor, EndTurn{});
  } else if (cmd == "forfeit") {
    forfeit(actor);
  } else if (cmd == "pick" || cmd == "p") {
    const auto id = args.size() == 1 ? findHeroByName(args[0], match_.heroesOffered())
                                     : std::nullopt;
    if (!id)
      out_ << "usage: pick <hero name or number from the list>\n";
    else
      apply(actor, Pick{*id});
  } else if (cmd == "step" || cmd == "s" || cmd == "phase" || cmd == "ph" ||
             cmd == "ability" || cmd == "a") {
    const auto hex = parseHex(args);
    if (!hex)
      out_ << "usage: " << cmd << " <q,r>, e.g. " << cmd << " 2,-1\n";
    else if (cmd == "step" || cmd == "s")
      apply(actor, Step{*hex});
    else if (cmd == "phase" || cmd == "ph")
      apply(actor, Phase{*hex});
    else
      apply(actor, UseAbility{*hex});
  } else if (cmd == "take" || cmd == "t") {
    // take <upgrade>, from the first open offer, or take <offer id> <upgrade>
    const auto open = match_.openOffers(actor);
    std::optional<int> offerId;
    const UpgradeOffer *offer = nullptr;
    std::string spec;
    if (args.size() == 1 && !open.empty()) {
      offer = open.front();
      offerId = offer->id;
      spec = args[0];
    } else if (args.size() == 2) {
      offerId = parseInt(args[0]);
      for (const UpgradeOffer *o : open)
        if (offerId && o->id == *offerId)
          offer = o;
      spec = args[1];
    }
    const auto upgrade = offerId ? findUpgradeBySpec(spec, offer) : std::nullopt;
    if (!offerId || !upgrade)
      out_ << "usage: take <upgrade name or number>, or take <offer id> <upgrade>\n";
    else
      apply(actor, Take{*offerId, *upgrade});
  } else {
    out_ << "unknown command '" << cmd << "', type 'help'\n";
  }
  return true;
}

void TextUi::apply(int seat, const Action &action) {
  const Result r = match_.apply(seat, action);
  if (!r.ok()) {
    out_ << errorReply(r.error) << '\n';
    return;
  }
  printEvents(r.events);
  out_ << '\n';
  printSituation();
}

void TextUi::forfeit(int seat) {
  const Result r = match_.forfeit(seat);
  if (!r.ok())
    out_ << errorReply(r.error) << '\n';
  else
    printEvents(r.events);
}

// ---- Output ----

std::string TextUi::player(int seat) const {
  std::string s = "P" + std::to_string(seat);
  if (const auto h = match_.pickedHero(seat))
    s += " " + std::string(heroDefinition(*h).name);
  return s;
}

void TextUi::printHelp() const {
  out_ << "Commands (the player to act is used unless the command starts with p0 or p1):\n"
          "  pick <hero>        pick a hero by name or by its number in the list\n"
          "  step <q,r>    s    step to an adjacent hex (a slice if you stay next to the enemy)\n"
          "  phase <q,r>   ph   Perseus: pass through a boulder to the hex beyond\n"
          "  ability <q,r> a    use the hero's ability on a target\n"
          "  end           e    end the turn\n"
          "  take <upgrade>     take an upgrade by name or number; take <offer> <upgrade>\n"
          "  options       o    list what the player may do\n"
          "  board         b    show the board and the state\n"
          "  heroes        i    show the heroes' rules and upgrades\n"
          "  reach         r    hexes the active hero can reach this turn\n"
          "  forfeit            give up the match\n"
          "  quit          q\n"
          "  p0 <command>, p1 <command>   act as that player (try moves out of turn)\n"
          "Hexes are axial coordinates q,r as printed under each hex of the board.\n";
}

void TextUi::printSituation() const {
  switch (match_.phase()) {
  case MatchPhase::HeroSelect:
    printChoices(match_.pickTurn());
    return;
  case MatchPhase::Over:
    return;
  case MatchPhase::Playing:
  case MatchPhase::Upgrades:
    printBoard();
    printStatus();
    if (const auto seat = match_.seatToAct())
      printChoices(*seat);
    return;
  }
}

void TextUi::printBoard() const {
  const RoundState *r = match_.round();
  if (!r)
    return;
  const Board &board = r->board();
  const int n = board.radius();

  // Marks for the moves of the player to act; later ones win, so a hex that
  // is both a step and an ability target shows the step ('options' lists both)
  std::map<Hex, char> marks;
  if (const auto seat = match_.seatToAct()) {
    const Options o = match_.options(*seat);
    for (Hex h : o.abilityTargets)
      marks[h] = '!';
    for (Hex h : o.steps)
      marks[h] = '+';
    for (Hex h : o.phases)
      marks[h] = '>';
    for (const SlicePreview &s : o.slices)
      marks[s.at] = 'x';
  }

  // Pointy-top layout: a hex is 6 characters wide and each row is shifted by
  // half a hex, so the column of (q, r) is (2q + r) half-hexes from the middle
  const std::size_t width = static_cast<std::size_t>(12 * n + 6);
  for (int row = -n; row <= n; ++row) {
    std::string content(width, ' ');
    std::string coords(width, ' ');
    const int qMin = std::max(-n, -row - n);
    const int qMax = std::min(n, -row + n);
    for (int q = qMin; q <= qMax; ++q) {
      const Hex h{q, row};
      const std::size_t col = static_cast<std::size_t>((2 * q + row + 2 * n) * 3);

      std::string cell;
      if (r->hero(0).position == h)
        cell = "[0]";
      else if (r->hero(1).position == h)
        cell = "[1]";
      else {
        const auto shrine = r->shrines().find(h);
        cell = cellText(board.at(h), shrine != r->shrines().end() ? shrine->second
                                                                  : std::nullopt);
      }
      content.replace(col + 1, 3, cell);
      if (const auto m = marks.find(h); m != marks.end())
        content[col + 4] = m->second;

      const std::string label = h.toString();
      coords.replace(col + (6 - std::min<std::size_t>(label.size(), 6)) / 2,
                     std::min<std::size_t>(label.size(), 6), label);
    }
    out_ << content << '\n' << coords << '\n';
  }
  out_ << "[0] [1] heroes  ### boulder  ::: scree  ~~~ chasm  $ shrine (s claimed)  "
          "(O) Omphalos\n"
          "marks: + step  x slice  > pass through a boulder  ! ability target\n\n";
}

void TextUi::printStatus() const {
  const MatchState *st = match_.state();
  const RoundState *r = match_.round();
  if (!st || !r)
    return;

  out_ << "Round " << st->roundNumber() << ", wins " << st->roundsWon()[0] << "-"
       << st->roundsWon()[1] << " (first to " << st->rules().roundWins << "), turn "
       << r->turn() << ", " << player(r->active()) << " to act, slices " << r->slicesUsed()
       << "/" << st->rules().sliceCap << ", ability " << (r->abilityUsedThisTurn() ? "used" : "unused");
  if (const auto t = r->turnsUntilCollapse())
    out_ << ", ring " << r->board().survivingRadius() << " falls in " << *t << " turn(s)";
  out_ << '\n';

  for (const HeroState &h : r->heroes()) {
    out_ << "  " << player(h.index()) << "  HP " << h.health << "/" << h.maxHealth()
         << "  MP " << h.mp << " (" << h.mpPerTurn() << "/turn)  cooldown "
         << h.cooldownRemaining << "/" << h.abilityCooldown() << "  range "
         << h.abilityRange();
    if (h.inHeel())
      out_ << "  Heel";
    else if (h.inIchor())
      out_ << "  Ichor";
    if (h.affectedByGorgonsGaze)
      out_ << "  petrified";
    out_ << "  upgrades: " << upgradeNames(h.upgrades()) << '\n';
  }
}

void TextUi::printChoices(int seat) const {
  switch (match_.phase()) {
  case MatchPhase::HeroSelect: {
    if (seat != match_.pickTurn()) {
      out_ << player(match_.pickTurn()) << " is picking.\n";
      return;
    }
    out_ << player(seat) << ", pick a hero:\n";
    const auto offered = match_.heroesOffered();
    for (std::size_t i = 0; i < offered.size(); ++i) {
      const HeroDefinition &h = heroDefinition(offered[i]);
      out_ << "  " << i + 1 << ") " << h.name << ", " << h.archetype << ". " << h.passiveName
           << " / " << h.abilityName << " (cooldown " << h.abilityCooldown << ")\n";
    }
    return;
  }
  case MatchPhase::Over:
    return;
  case MatchPhase::Playing:
  case MatchPhase::Upgrades:
    break;
  }

  const auto offers = match_.openOffers(seat);
  for (const UpgradeOffer *o : offers) {
    out_ << player(seat) << ", offer " << o->id << " (" << offerReason(o->reason) << "), take "
         << o->picks - static_cast<int>(o->taken.size()) << ":\n";
    for (std::size_t i = 0; i < o->choices.size(); ++i) {
      const UpgradeDefinition &u = upgradeDefinition(o->choices[i]);
      const bool taken = std::find(o->taken.begin(), o->taken.end(), u.id) != o->taken.end();
      out_ << "  " << i + 1 << ") " << u.key << (taken ? " (taken)" : "") << ": " << u.text
           << '\n';
    }
  }
  if (!offers.empty() || match_.phase() != MatchPhase::Playing) {
    if (offers.empty())
      out_ << player(seat) << " has nothing to take.\n";
    return;
  }

  const RoundState *r = match_.round();
  if (!r || r->active() != seat) {
    out_ << player(seat) << " waits for the other player.\n";
    return;
  }

  const Options o = match_.options(seat);
  out_ << player(seat) << " may:\n  step    " << hexes(o.steps) << '\n';
  if (!o.slices.empty()) {
    out_ << "  slices ";
    for (const SlicePreview &s : o.slices)
      out_ << " " << s.at.toString() << " (wound " << s.wound << ", slam " << s.slam
           << (s.fell ? ", falls" : "") << ", enemy ends on " << s.enemyEnds.toString() << ")";
    out_ << '\n';
  }
  if (!o.phases.empty())
    out_ << "  phase   " << hexes(o.phases) << '\n';
  const HeroDefinition &def = r->hero(seat).definition();
  out_ << "  ability " << def.abilityName << ": "
       << (o.abilityUsable ? hexes(o.abilityTargets) : std::string("not usable now")) << '\n'
       << "  end\n";
}

void TextUi::printHeroes() const {
  const RoundState *r = match_.round();
  if (!r) {
    for (const HeroDefinition &h : heroCatalog())
      out_ << h.name << (h.playable() ? "" : " (not playable yet)") << ": " << h.passiveName
           << ": " << h.passiveText << "\n  " << h.abilityName << ": " << h.abilityText
           << "\n";
    return;
  }
  for (const HeroState &hero : r->heroes()) {
    const HeroDefinition &h = hero.definition();
    out_ << player(hero.index()) << ", " << h.epithet << "\n  " << h.passiveName << ": "
         << h.passiveText << "\n  " << h.abilityName << " (cooldown " << hero.abilityCooldown()
         << ", range " << hero.abilityRange() << ", damage " << hero.abilityDamage()
         << ", push " << hero.abilityPush() << "): " << h.abilityText << '\n';
    for (UpgradeId id : hero.upgrades())
      out_ << "  + " << upgradeDefinition(id).name << ": " << upgradeDefinition(id).text << '\n';
  }
}

void TextUi::printReachable() const {
  const RoundState *r = match_.round();
  if (!r || r->isOver()) {
    out_ << "no round is being played\n";
    return;
  }
  const HeroState &h = r->activeHero();
  out_ << player(h.index()) << " can reach with " << h.mp << " MP:";
  for (const auto &[hex, cost] : Movement::reachable(*r, h))
    out_ << ' ' << hex.toString() << " (" << cost << ")";
  out_ << '\n';
}

void TextUi::printEvents(const std::vector<Event> &events) const {
  for (const Event &event : events) {
    std::visit(
        [this](const auto &e) {
          using T = std::decay_t<decltype(e)>;
          if constexpr (std::is_same_v<T, TurnBegan>)
            out_ << "  Turn " << e.turn << ": " << player(e.hero) << ", " << e.movePoints
                 << " move points.\n";
          else if constexpr (std::is_same_v<T, TurnEnded>)
            out_ << "  " << player(e.hero) << " ends turn " << e.turn << ".\n";
          else if constexpr (std::is_same_v<T, Stepped>)
            out_ << "  " << player(e.hero) << (e.cost == 0 ? " dashes to " : " steps to ")
                 << e.to.toString() << ".\n";
          else if constexpr (std::is_same_v<T, Sliced>)
            out_ << "  " << player(e.attacker) << " slices " << player(e.defender) << " for "
                 << e.raw << ".\n";
          else if constexpr (std::is_same_v<T, AbilityUsed>)
            out_ << "  " << player(e.hero) << " uses " << e.abilityId << " on "
                 << e.target.toString() << ".\n";
          else if constexpr (std::is_same_v<T, Phased>)
            out_ << "  " << player(e.hero) << " passes through " << e.through.toString()
                 << " to " << e.to.toString() << ".\n";
          else if constexpr (std::is_same_v<T, Petrified>)
            out_ << "  " << player(e.hero) << " is turned to stone for their next turn.\n";
          else if constexpr (std::is_same_v<T, Pushed>)
            out_ << "  " << player(e.hero) << " is pushed " << e.hexes << " to "
                 << e.to.toString() << ".\n";
          else if constexpr (std::is_same_v<T, Slammed>)
            out_ << "  " << player(e.hero) << " slams into " << e.into.toString() << " for "
                 << e.damage << ".\n";
          else if constexpr (std::is_same_v<T, Fell>)
            out_ << "  " << player(e.hero) << " falls at " << e.into.toString()
                 << " and lands on " << e.landedOn.toString() << ".\n";
          else if constexpr (std::is_same_v<T, Damaged>)
            out_ << "  " << player(e.hero) << " takes " << e.wound << " (raw " << e.raw
                 << " + " << e.extra << "), " << e.healthAfter << " HP left.\n";
          else if constexpr (std::is_same_v<T, ShrineClaimed>)
            out_ << "  " << player(e.hero) << " claims the shrine at " << e.where.toString()
                 << ".\n";
          else if constexpr (std::is_same_v<T, RingCollapsed>)
            out_ << "  Ring " << e.radius << " falls into the sea, " << e.hexes.size()
                 << " hexes lost.\n";
          else if constexpr (std::is_same_v<T, ParityFlipped>)
            out_ << "  " << player(e.hero) << " is in " << (e.inHeel ? "Heel" : "Ichor") << ".\n";
          else if constexpr (std::is_same_v<T, RoundEnded>)
            out_ << "  Round over: "
                 << (e.winner ? player(*e.winner) + " wins by " : std::string())
                 << roundEndReason(e.reason) << ".\n";
          else if constexpr (std::is_same_v<T, HeroPicked>)
            out_ << "  P" << e.seat << " picks " << heroDefinition(e.hero).name << ".\n";
          else if constexpr (std::is_same_v<T, RoundStarted>)
            out_ << "\n=== Round " << e.round << ", " << player(e.firstPlayer)
                 << " moves first ===\n";
          else if constexpr (std::is_same_v<T, OfferOpened>)
            out_ << "  " << player(e.player) << " is offered upgrades (" << offerReason(e.reason)
                 << ").\n";
          else if constexpr (std::is_same_v<T, UpgradeTaken>)
            out_ << "  " << player(e.player) << " takes " << upgradeDefinition(e.upgrade).name
                 << ".\n";
          else if constexpr (std::is_same_v<T, MatchEnded>)
            out_ << "\n=== Match over: " << player(e.winner) << " wins"
                 << (e.reason == MatchEndReason::Forfeit ? " by forfeit" : "") << " ===\n";
        },
        event);
  }
}

void TextUi::printPrompt() const {
  const auto seat = match_.seatToAct();
  out_ << (seat ? player(*seat) : std::string("?")) << "> " << std::flush;
}

} // namespace Game::Cli
