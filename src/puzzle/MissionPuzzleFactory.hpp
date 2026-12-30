#pragma once

#include "puzzle/Puzzle.hpp"

#include <memory>
#include <string>

namespace neurostrike {

struct MissionPuzzleConfig {
    int wireCount = 4;
    float wireTimer = 20.0f;
    float circuitTimer = 25.0f;
    int syncRequiredHits = 3;
    float syncBarSpeed = 1.15f;
    float syncZoneWidth = 0.22f;
    float syncTimer = 16.0f;
};

/**
 * Loads mission puzzle parameters from JSON and instantiates configured puzzles.
 */
class MissionPuzzleFactory {
public:
    bool loadConfig(const std::string& path, std::string& outError);
    std::unique_ptr<Puzzle> create(MissionPuzzleType type) const;

private:
    MissionPuzzleConfig config_;
};

}  // namespace neurostrike
