#include "lobby/Room.hpp"

#include "log/Log.hpp"
#include "protocol/Format.hpp"
#include "rules/MatchState.hpp"
#include "session/Player.hpp"

#include <algorithm>
#include <type_traits>
#include <variant>

namespace agon::lobby {

using namespace Game::Rules;
using protocol::Line;
using session::Player;

Room::Room(int id, Player& creator, std::uint64_t seed) : id_(id), match_(seed) {
    seats_[0] = &creator;
    creator.roomId = id_;
    creator.send(Line("JOINED") << id_ << 0);
}

bool Room::paused() const {
    if (waiting() || finished_) return false;
    return !seats_[0]->online() || !seats_[1]->online();
}

int Room::seatOf(const Player& player) const {
    if (seats_[0] == &player) return 0;
    if (seats_[1] == &player) return 1;
    return -1;
}

// ---- Příchod a odchod ----

void Room::join(Player& player) {
    seats_[1] = &player;
    player.roomId = id_;
    player.send(Line("JOINED") << id_ << 1);
    seats_[0]->send(Line("OPPONENT_JOINED") << player.nick());

    // Výběr hrdinů začíná hned (§8)
    sendBoth(playerLines());
    sendBoth(pickTurnLine());
    log::info("místnost " + std::to_string(id_) + ": " + seats_[0]->nick() + " proti "
              + player.nick());
}

void Room::forfeit(Player& player) {
    const int seat = seatOf(player);
    if (seat < 0 || waiting() || finished_) return;
    const Result result = match_.forfeit(seat);
    if (!result.ok()) return;
    ++version_;
    dispatch(result.events);
}

// ---- Akce ----

void Room::act(Player& player, std::optional<int> version, const Action& action) {
    const int seat = seatOf(player);
    if (seat < 0 || waiting() || finished_) return player.error("BAD_STATE");

    // Pořadí kontrol podle §9.4; zbytek (na tahu, nabídka, pravidla) hlídá Match
    if (paused()) return player.fail("PAUSED");
    if (version && *version != version_) return player.fail("STALE");

    const Result result = match_.apply(seat, action);
    if (!result.ok()) {
        const protocol::Refusal r = protocol::refusal(result.error);
        return r.fail ? player.fail(r.code) : player.error(r.code);
    }

    player.send("OK");
    ++version_;
    dispatch(result.events);
}

void Room::dispatch(const std::vector<Event>& events) {
    std::vector<std::string> block; // rozpracovaný blok EVENTS
    auto flush = [&] {
        if (block.empty()) return;
        sendBoth(Line("EVENTS_BEGIN") << version_);
        sendBoth(block);
        sendBoth("EVENTS_END");
        block.clear();
    };
    const MatchState* state = match_.state();
    auto wins = [&](int seat) { return state ? state->roundsWon()[seat] : 0; };

    for (std::size_t i = 0; i < events.size(); ++i) {
        const Event& event = events[i];

        // Události kola jdou do bloku EVENTS
        if (std::optional<std::string> line = protocol::eventLine(event)) {
            block.push_back(std::move(*line));
            if (const auto* ended = std::get_if<RoundEnded>(&event)) {
                flush();
                sendBoth(Line("ROUND_RESULT") << protocol::opt(ended->winner)
                                              << protocol::reasonKey(ended->reason) << wins(0)
                                              << wins(1));
            }
            continue;
        }

        // Ostatní jsou samostatné zprávy, které se do bloku vkládat nesmí (§1)
        flush();
        std::visit(
            [&](const auto& e) {
                using T = std::decay_t<decltype(e)>;
                if constexpr (std::is_same_v<T, HeroPicked>) {
                    sendBoth(Line("HERO_PICKED") << e.seat << protocol::heroKey(e.hero));
                } else if constexpr (std::is_same_v<T, RoundStarted>) {
                    sendBoth(Line("ROUND_START") << e.round << e.firstPlayer);
                    // Snímek je stav po celé akci, takže už obsahuje i následující
                    // události začátku tahu. Ty jsou v absolutních hodnotách, klient je
                    // může použít znovu.
                    sendBoth(snapshot());
                } else if constexpr (std::is_same_v<T, OfferOpened>) {
                    Player* owner = seats_[e.player & 1];
                    Player* other = seats_[1 - (e.player & 1)];
                    owner->send(Line("OFFER") << e.offerId << e.picks << protocol::reasonKey(e.reason)
                                              << protocol::upgradeList(e.choices));
                    other->send(Line("OPPONENT_CHOOSING") << e.player);
                } else if constexpr (std::is_same_v<T, UpgradeTaken>) {
                    sendBoth(Line("UPGRADE_TAKEN") << e.player << protocol::upgradeKey(e.upgrade));
                    // Začíná-li hned nové kolo, snímek pošle ROUND_START
                    const bool roundFollows =
                        std::any_of(events.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                                    events.end(), [](const Event& next) {
                                        return std::holds_alternative<RoundStarted>(next);
                                    });
                    if (!roundFollows) sendBoth(snapshot());
                } else if constexpr (std::is_same_v<T, MatchEnded>) {
                    sendBoth(matchEndedLine(e.winner, e.reason));
                    finished_ = true;
                    log::info("místnost " + std::to_string(id_) + ": konec zápasu, vyhrál "
                              + seats_[e.winner & 1]->nick());
                }
            },
            event);
    }
    flush();

    if (match_.phase() == MatchPhase::HeroSelect) {
        sendBoth(pickTurnLine());
    } else if (std::optional<int> actor = match_.seatToAct()) {
        sendOptions(*actor);
    }
}

void Room::sendOptions(int seat) {
    if (paused() || match_.phase() != MatchPhase::Playing) return;
    const RoundState* round = match_.round();
    if (!round || round->isOver() || round->active() != seat) return;
    if (!match_.openOffers(seat).empty()) return; // nabídka ze svatyně tah pozastaví (§10)
    seats_[seat]->sendAll(protocol::optionsBlock(match_.options(seat), version_));
}

// ---- Výpadky ----

void Room::onOffline(Player& player) {
    const int seat = seatOf(player);
    if (seat < 0 || waiting() || finished_) return;
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(kGracePeriod).count();
    seats_[1 - seat]->send(Line("OPPONENT_STATUS") << seat << "offline" << int(seconds));
}

void Room::onOnline(Player& player, bool wasOffline, Clock::time_point now) {
    const int seat = seatOf(player);
    if (seat < 0 || waiting() || finished_) return;
    Player& opponent = *seats_[1 - seat];

    // Obnovení stavu (§4.4)
    if (match_.phase() == MatchPhase::HeroSelect) {
        player.sendAll(playerLines());
        for (int s : {0, 1})
            if (std::optional<HeroId> hero = match_.pickedHero(s))
                player.send(Line("HERO_PICKED") << s << protocol::heroKey(*hero));
        player.send(pickTurnLine());
    } else {
        player.sendAll(snapshot());
        for (const UpgradeOffer* offer : match_.openOffers(seat)) {
            std::vector<UpgradeId> left = offer->choices;
            for (UpgradeId taken : offer->taken)
                if (auto it = std::find(left.begin(), left.end(), taken); it != left.end())
                    left.erase(it);
            player.send(Line("OFFER") << offer->id
                                      << offer->picks - static_cast<int>(offer->taken.size())
                                      << protocol::reasonKey(offer->reason)
                                      << protocol::upgradeList(left));
        }
        sendOptions(seat);
    }

    if (!opponent.online() && opponent.goneAt) {
        const auto left = std::chrono::ceil<std::chrono::seconds>(*opponent.goneAt - now).count();
        player.send(Line("OPPONENT_STATUS") << 1 - seat << "offline"
                                            << int(std::max<long long>(left, 0)));
    }

    if (wasOffline) {
        opponent.send(Line("OPPONENT_STATUS") << seat << "online");
        // Hráč na tahu dostane znovu OPTIONS (§4.3)
        sendOptions(1 - seat);
    }
}

void Room::tick(Clock::time_point now) {
    if (waiting() || finished_) return;
    for (int seat : {0, 1}) {
        Player& player = *seats_[seat];
        if (player.online() || !player.goneAt || *player.goneAt > now) continue;
        log::info("místnost " + std::to_string(id_) + ": " + player.nick()
                  + " se nevrátil, kontumace");
        seats_[1 - seat]->send(Line("OPPONENT_STATUS") << seat << "gone");
        forfeit(player);
        return;
    }
}

// ---- Zprávy ----

void Room::sendBoth(std::string_view line) {
    for (Player* p : seats_)
        if (p) p->send(line);
}

void Room::sendBoth(const std::vector<std::string>& lines) {
    for (Player* p : seats_)
        if (p) p->sendAll(lines);
}

std::vector<std::string> Room::snapshot() const {
    std::array<protocol::SeatInfo, 2> seats;
    for (int s : {0, 1})
        if (seats_[s]) seats[s] = {seats_[s]->nick(), seats_[s]->online()};
    return protocol::snapshotBlock(match_, version_, seats);
}

std::vector<std::string> Room::playerLines() const {
    std::vector<std::string> out;
    for (int s : {0, 1})
        if (seats_[s]) out.push_back(protocol::playerLine(s, {seats_[s]->nick(), seats_[s]->online()}));
    return out;
}

std::string Room::pickTurnLine() const {
    return Line("PICK_TURN") << version_ << match_.pickTurn()
                             << protocol::heroList(match_.heroesOffered());
}

std::string Room::matchEndedLine(int winner, MatchEndReason reason) const {
    const MatchState* state = match_.state();
    const int w0 = state ? state->roundsWon()[0] : 0;
    const int w1 = state ? state->roundsWon()[1] : 0;
    return Line("MATCH_ENDED") << winner << w0 << w1 << protocol::reasonKey(reason);
}

} // namespace agon::lobby
