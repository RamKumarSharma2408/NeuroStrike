#include "puzzle/MissionPuzzleFactory.hpp"
#include "puzzle/ArithmeticPuzzle.hpp"
#include "puzzle/BombDefusePuzzle.hpp"
#include "puzzle/CipherPuzzle.hpp"
#include "puzzle/CircuitReroutePuzzle.hpp"
#include "puzzle/FrequencyTuningPuzzle.hpp"
#include "puzzle/KeypadMemoryPuzzle.hpp"
#include "puzzle/PatternSyncPuzzle.hpp"
#include "puzzle/WireMatchPuzzle.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace neurostrike {

bool MissionPuzzleFactory::loadConfig(const std::string& path, std::string& outError) {
    std::ifstream file(path);
    if (!file.is_open()) {
        outError = "Could not open mission puzzles config: " + path;
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const nlohmann::json::parse_error& err) {
        outError = std::string("JSON parse error: ") + err.what();
        return false;
    }

    config_ = MissionPuzzleConfig{};
    if (root.contains("wire_match")) {
        const auto& w = root.at("wire_match");
        config_.wireCount = w.value("wireCount", config_.wireCount);
        config_.wireTimer = w.value("timerLimit", config_.wireTimer);
    }
    if (root.contains("circuit_reroute")) {
        const auto& c = root.at("circuit_reroute");
        config_.circuitTimer = c.value("timerLimit", config_.circuitTimer);
    }
    if (root.contains("pattern_sync")) {
        const auto& p = root.at("pattern_sync");
        config_.syncRequiredHits = p.value("requiredHits", config_.syncRequiredHits);
        config_.syncBarSpeed = p.value("barSpeed", config_.syncBarSpeed);
        config_.syncZoneWidth = p.value("zoneWidth", config_.syncZoneWidth);
        config_.syncTimer = p.value("timerLimit", config_.syncTimer);
    }
    if (root.contains("keypad_memory")) {
        config_.keypadTimer = root.at("keypad_memory").value("timerLimit", config_.keypadTimer);
    }
    if (root.contains("frequency_tuning")) {
        config_.freqTimer = root.at("frequency_tuning").value("timerLimit", config_.freqTimer);
    }
    if (root.contains("bomb_defuse")) {
        config_.bombTimer = root.at("bomb_defuse").value("timerLimit", config_.bombTimer);
    }

    return true;
}

bool MissionPuzzleFactory::loadLogicGridBank(const std::string& path, std::string& outError) {
    LogicGridPuzzle loader;
    if (!loader.loadBank(path, outError)) {
        return false;
    }
    logicBank_ = loader.bank();
    return true;
}

std::unique_ptr<Puzzle> MissionPuzzleFactory::create(MissionPuzzleType type) const {
    switch (type) {
        case MissionPuzzleType::WireMatch: {
            auto p = std::make_unique<WireMatchPuzzle>();
            p->configure(config_.wireCount, config_.wireTimer);
            return p;
        }
        case MissionPuzzleType::CircuitReroute: {
            auto p = std::make_unique<CircuitReroutePuzzle>();
            p->configure(config_.circuitTimer);
            return p;
        }
        case MissionPuzzleType::PatternSync: {
            auto p = std::make_unique<PatternSyncPuzzle>();
            p->configure(config_.syncRequiredHits, config_.syncBarSpeed, config_.syncZoneWidth, config_.syncTimer);
            return p;
        }
        case MissionPuzzleType::KeypadMemory: {
            auto p = std::make_unique<KeypadMemoryPuzzle>();
            p->configure(config_.keypadTimer);
            return p;
        }
        case MissionPuzzleType::FrequencyTuning: {
            auto p = std::make_unique<FrequencyTuningPuzzle>();
            p->configure(config_.freqTimer);
            return p;
        }
        case MissionPuzzleType::BombDefuse: {
            auto p = std::make_unique<BombDefusePuzzle>();
            p->configure(config_.bombTimer);
            return p;
        }
        case MissionPuzzleType::Arithmetic:
            return std::make_unique<ArithmeticPuzzle>();
        case MissionPuzzleType::Cipher:
            return std::make_unique<CipherPuzzle>();
        case MissionPuzzleType::LogicGrid: {
            auto p = std::make_unique<LogicGridPuzzle>();
            p->setQuestions(logicBank_);
            return p;
        }
    }
    return nullptr;
}

}  // namespace neurostrike
