#pragma once

#include "rules/Match.hpp"

#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace Game::Cli {

/// A hot-seat text client for testing the rules without the network. Both
/// players type at the same terminal; every command goes through Match::apply,
/// exactly as a message from the network will.
class TextUi {
public:
  /// `echo` prints each command read, for input piped from a file
  TextUi(std::uint64_t seed, std::istream &in, std::ostream &out, bool echo);

  /// Runs until the input ends or a player types quit
  void run();

private:
  /// Handles one line, false to quit
  bool handle(const std::string &line);

  void apply(int seat, const Rules::Action &action);
  void forfeit(int seat);

  void printHelp() const;
  void printSituation() const;
  void printBoard() const;
  void printStatus() const;
  void printHeroes() const;
  void printChoices(int seat) const;
  void printReachable() const;
  void printEvents(const std::vector<Rules::Event> &events) const;
  void printPrompt() const;

  std::string player(int seat) const;

  Rules::Match match_;
  std::uint64_t seed_;
  std::istream &in_;
  std::ostream &out_;
  bool echo_;
};

} // namespace Game::Cli
