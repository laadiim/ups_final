cmake_minimum_required(VERSION 3.20)
project(agon_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# compile_commands.json pro editor (clangd), aby znal -std=c++20 a cesty k hlavičkám.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# Pravidla hry: čistá logika bez soketů, testovatelná samostatně.
add_library(agon_rules STATIC
    src/rules/Hex.cpp
    src/rules/Board.cpp
    src/rules/Random.cpp
    src/rules/Upgrades.cpp
    src/rules/Heroes.cpp
    src/rules/HeroState.cpp
    src/rules/LineOfSight.cpp
    src/rules/Movement.cpp
    src/rules/Combat.cpp
    src/rules/RoundState.cpp
    src/rules/MapGenerator.cpp
    src/rules/MatchState.cpp
    src/rules/Match.cpp
    src/rules/abilities/Registry.cpp
    src/rules/abilities/MyrmidonCharge.cpp
    src/rules/abilities/HerculeanThrow.cpp
    src/rules/abilities/GorgonsGaze.cpp
    src/rules/abilities/BowOfIthaca.cpp
)
target_include_directories(agon_rules PUBLIC src)

# Síť, protokol, relace a lobby.
add_library(agon_core STATIC
    src/config/Config.cpp
    src/log/Log.cpp
    src/protocol/Message.cpp
    src/protocol/Format.cpp
    src/session/Player.cpp
    src/lobby/Room.cpp
    src/lobby/Lobby.cpp
    src/net/Server.cpp
)
target_include_directories(agon_core PUBLIC src)
target_link_libraries(agon_core PUBLIC agon_rules)

add_executable(agon-server src/main.cpp)
target_link_libraries(agon-server PRIVATE agon_core)

# Textový klient pro zkoušení pravidel bez sítě (oba hráči u jedné klávesnice).
add_executable(agon-cli
    src/cli/main.cpp
    src/cli/TextUi.cpp
)
target_link_libraries(agon-cli PRIVATE agon_rules)

enable_testing()
add_executable(agon-tests
    tests/main.cpp
    tests/CombatTests.cpp
    tests/RoundTests.cpp
    tests/AbilityTests.cpp
    tests/MatchStateTests.cpp
    tests/MapGeneratorTests.cpp
    tests/MatchTests.cpp
    tests/LobbyTests.cpp
)
target_link_libraries(agon-tests PRIVATE agon_core)
add_test(NAME agon-tests COMMAND agon-tests)
