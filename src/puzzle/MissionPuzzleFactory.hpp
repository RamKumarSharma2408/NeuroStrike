#pragma once

#include "puzzle/LogicGridPuzzle.hpp"
#include "puzzle/Puzzle.hpp"

#include <memory>
#include <string>
#include <vector>

namespace neurostrike {

struct MissionPuzzleConfig {
    int wireCount = 4;
    float wireTimer = 20.0f;
    float circuitTimer = 25.0f;
    int syncRequiredHits = 3;
    float syncBarSpeed = 1.15f;
    float syncZoneWidth = 0.22f;
    float syncTimer = 16.0f;
    float keypadTimer = 20.0f;
    float freqTimer = 22.0f;
    float bombTimer = 16.0f;
};

/**
 * Loads mission and upgrade puzzle data from JSON and instantiates configured puzzles.
 */
class MissionPuzzleFactory {
public:
    bool loadConfig(const std::string& path, std::string& outError);
    bool loadLogicGridBank(const std::string& path, std::string& outError);
    std::unique_ptr<Puzzle> create(MissionPuzzleType type) const;

private:
    MissionPuzzleConfig config_;
    std::vector<LogicGridQuestion> logicBank_;
};

}  // namespace neurostrike
