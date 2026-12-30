#include "puzzle/LogicGridPuzzle.hpp"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

namespace neurostrike {

bool LogicGridPuzzle::loadBank(const std::string& path, std::string& outError) {
    std::ifstream file(path);
    if (!file.is_open()) {
        outError = "Could not open logic grid bank: " + path;
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const nlohmann::json::parse_error& err) {
        outError = std::string("JSON parse error: ") + err.what();
        return false;
    }

    if (!root.contains("questions") || !root.at("questions").is_array()) {
        outError = "Logic grid JSON missing 'questions' array.";
        return false;
    }

    std::vector<LogicGridQuestion> parsed;
    for (const auto& q : root.at("questions")) {
        LogicGridQuestion item;
        item.id = q.at("id").get<std::string>();
        item.difficulty = q.value("difficulty", 1);
        item.clue1 = q.at("clue1").get<std::string>();
        item.clue2 = q.at("clue2").get<std::string>();
        item.question = q.at("question").get<std::string>();
        const auto& opts = q.at("options");
        if (!opts.is_array() || opts.size() != 4) {
            outError = "Logic grid question must have 4 options: " + item.id;
            return false;
        }
        for (size_t i = 0; i < 4; ++i) {
            item.options[i] = opts[i].get<std::string>();
        }
        item.correctIndex = q.at("correctIndex").get<int>();
        if (item.correctIndex < 0 || item.correctIndex >= 4) {
            outError = "Invalid correctIndex for question: " + item.id;
            return false;
        }
        parsed.push_back(std::move(item));
    }

    if (parsed.empty()) {
        outError = "Logic grid question bank is empty.";
        return false;
    }

    bank_ = std::move(parsed);
    return true;
}

void LogicGridPuzzle::setQuestions(std::vector<LogicGridQuestion> bank) {
    bank_ = std::move(bank);
}

void LogicGridPuzzle::start(int difficulty) {
    const int tier = std::clamp(difficulty, 1, 3);
    totalTime_ = (tier == 1) ? 40.0f : (tier == 2 ? 35.0f : 30.0f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;

    if (bank_.empty()) {
        current_ = LogicGridQuestion{
            "logic_fallback", 1,
            "A IS BEFORE B", "C IS AFTER B",
            "WHO IS FIRST?", {"A", "B", "C", "NONE"}, 0
        };
        return;
    }

    auto isUnused = [&](const LogicGridQuestion& q) {
        return usedIds_ == nullptr || usedIds_->find(q.id) == usedIds_->end();
    };

    for (const auto& q : bank_) {
        if (q.difficulty == tier && isUnused(q)) {
            current_ = q;
            return;
        }
    }
    for (const auto& q : bank_) {
        if (isUnused(q)) {
            current_ = q;
            return;
        }
    }
    current_ = bank_.front();
}

void LogicGridPuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }

    if (input.key == PuzzleKey::Num1) { chooseOption(0); return; }
    if (input.key == PuzzleKey::Num2) { chooseOption(1); return; }
    if (input.key == PuzzleKey::Num3) { chooseOption(2); return; }
    if (input.key == PuzzleKey::Num4) { chooseOption(3); return; }

    if (input.clicked) {
        constexpr int kStartY = 178;
        constexpr int kRowH = 38;
        for (int i = 0; i < 4; ++i) {
            const int ry = kStartY + i * kRowH;
            if (input.clickX >= 24 && input.clickX <= kPanelW - 24 &&
                input.clickY >= ry && input.clickY <= ry + 32) {
                chooseOption(i);
                return;
            }
        }
    }
}

void LogicGridPuzzle::chooseOption(int idx) {
    status_ = (idx == current_.correctIndex) ? PuzzleStatus::Won : PuzzleStatus::Lost;
}

void LogicGridPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
