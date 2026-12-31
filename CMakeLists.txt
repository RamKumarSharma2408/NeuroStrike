cmake_minimum_required(VERSION 3.16)
project(NeuroStrike VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_ttf REQUIRED)
find_package(SDL2_mixer REQUIRED)
find_package(nlohmann_json REQUIRED)

# Pure puzzle logic (no SDL dependency so unit tests run headless)
add_library(neurostrike_puzzle STATIC
    src/puzzle/WireMatchPuzzle.cpp
    src/puzzle/CircuitReroutePuzzle.cpp
    src/puzzle/PatternSyncPuzzle.cpp
    src/puzzle/KeypadMemoryPuzzle.cpp
    src/puzzle/FrequencyTuningPuzzle.cpp
    src/puzzle/BombDefusePuzzle.cpp
    src/puzzle/ArithmeticPuzzle.cpp
    src/puzzle/CipherPuzzle.cpp
    src/puzzle/LogicGridPuzzle.cpp
    src/puzzle/MissionPuzzleFactory.cpp
)
target_include_directories(neurostrike_puzzle PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(neurostrike_puzzle PUBLIC
    nlohmann_json::nlohmann_json
)

# Pure persistence logic (no SDL dependency)
add_library(neurostrike_persistence STATIC
    src/persistence/SaveManager.cpp
)
target_include_directories(neurostrike_persistence PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(neurostrike_persistence PUBLIC
    nlohmann_json::nlohmann_json
)

# Pure game-world logic (no SDL dependency so unit tests run headless)
add_library(neurostrike_world STATIC
    src/world/collision.c
    src/world/TileMap.cpp
)
target_include_directories(neurostrike_world PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(neurostrike_world PUBLIC
    nlohmann_json::nlohmann_json
    neurostrike_puzzle
)

# Pure AI logic (no SDL dependency so unit tests run headless)
add_library(neurostrike_ai STATIC
    src/ai/los.c
    src/ai/Pathfinder.cpp
    src/ai/AlertFSM.cpp
    src/ai/Guard.cpp
)
target_include_directories(neurostrike_ai PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(neurostrike_ai PUBLIC
    neurostrike_world
)

# Pure combat logic (no SDL dependency so unit tests run headless)
add_library(neurostrike_combat STATIC
    src/combat/CombatSystem.cpp
)
target_include_directories(neurostrike_combat PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(neurostrike_combat PUBLIC
    neurostrike_ai
)

# Main game executable
add_executable(neurostrike
    src/main.cpp
    src/core/Game.cpp
    src/core/AssetManager.cpp
    src/ui/PuzzleRenderer.cpp
    src/ui/MenuRenderer.cpp
    src/ui/DialogueManager.cpp
)
target_include_directories(neurostrike PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_definitions(neurostrike PRIVATE
    NEUROSTRIKE_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    NEUROSTRIKE_SOURCE_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)
target_link_libraries(neurostrike PRIVATE
    neurostrike_combat
    neurostrike_puzzle
    neurostrike_persistence
    $<$<TARGET_EXISTS:SDL2::SDL2main>:SDL2::SDL2main>
    SDL2::SDL2
    SDL2_image::SDL2_image
    SDL2_ttf::SDL2_ttf
    SDL2_mixer::SDL2_mixer
)

add_custom_command(TARGET neurostrike POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:neurostrike>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:neurostrike>/data"
    COMMENT "Copying assets and data next to neurostrike executable"
)

# Unit tests
enable_testing()
add_executable(neurostrike_tests
    tests/test_collision.cpp
)
target_compile_definitions(neurostrike_tests PRIVATE
    NEUROSTRIKE_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
target_link_libraries(neurostrike_tests PRIVATE
    neurostrike_world
)
add_test(NAME neurostrike_tests COMMAND neurostrike_tests)

add_executable(neurostrike_ai_tests
    tests/test_ai.cpp
)
target_link_libraries(neurostrike_ai_tests PRIVATE
    neurostrike_ai
)
add_test(NAME neurostrike_ai_tests COMMAND neurostrike_ai_tests)

add_executable(neurostrike_combat_tests
    tests/test_combat.cpp
)
target_link_libraries(neurostrike_combat_tests PRIVATE
    neurostrike_combat
)
add_test(NAME neurostrike_combat_tests COMMAND neurostrike_combat_tests)

add_executable(neurostrike_puzzle_tests
    tests/test_puzzles.cpp
)
target_compile_definitions(neurostrike_puzzle_tests PRIVATE
    NEUROSTRIKE_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
target_link_libraries(neurostrike_puzzle_tests PRIVATE
    neurostrike_puzzle
)
add_test(NAME neurostrike_puzzle_tests COMMAND neurostrike_puzzle_tests)

add_executable(neurostrike_upgrade_tests
    tests/test_upgrades_save.cpp
)
target_compile_definitions(neurostrike_upgrade_tests PRIVATE
    NEUROSTRIKE_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
target_link_libraries(neurostrike_upgrade_tests PRIVATE
    neurostrike_puzzle
    neurostrike_persistence
    neurostrike_combat
)
add_test(NAME neurostrike_upgrade_tests COMMAND neurostrike_upgrade_tests)

add_executable(neurostrike_reachability_tests
    tests/test_reachability.cpp
)
target_compile_definitions(neurostrike_reachability_tests PRIVATE
    NEUROSTRIKE_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
target_link_libraries(neurostrike_reachability_tests PRIVATE
    neurostrike_world
)
add_test(NAME neurostrike_reachability_tests COMMAND neurostrike_reachability_tests)

add_executable(neurostrike_easter_egg_tests
    tests/test_easter_eggs.cpp
)
target_compile_definitions(neurostrike_easter_egg_tests PRIVATE
    NEUROSTRIKE_SOURCE_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
target_link_libraries(neurostrike_easter_egg_tests PRIVATE
    neurostrike_world
    neurostrike_persistence
)
add_test(NAME neurostrike_easter_egg_tests COMMAND neurostrike_easter_egg_tests)
