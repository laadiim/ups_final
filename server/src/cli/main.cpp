// agon-cli: plays a match in the terminal, both players at one keyboard, to
// test the rules without the network
//
//   agon-cli [--seed N] [--echo]

#include "cli/TextUi.hpp"

#include <charconv>
#include <cstdio>
#include <iostream>
#include <random>
#include <string_view>

#include <unistd.h>

int main(int argc, char **argv) {
  std::uint64_t seed = std::random_device{}();
  bool echo = !isatty(STDIN_FILENO); // show the commands when they come from a file

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg = argv[i];
    if (arg == "--seed" && i + 1 < argc) {
      const std::string_view value = argv[++i];
      const auto [end, ec] = std::from_chars(value.data(), value.data() + value.size(), seed);
      if (ec != std::errc{} || end != value.data() + value.size()) {
        std::fprintf(stderr, "invalid seed: %s\n", argv[i]);
        return 2;
      }
    } else if (arg == "--echo") {
      echo = true;
    } else {
      std::fprintf(stderr, "usage: %s [--seed N] [--echo]\n", argv[0]);
      return arg == "--help" || arg == "-h" ? 0 : 2;
    }
  }

  Game::Cli::TextUi ui(seed, std::cin, std::cout, echo);
  ui.run();
  return 0;
}
