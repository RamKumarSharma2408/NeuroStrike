#pragma once

#include "puzzle/Puzzle.hpp"

#include <array>
#include <string>
#include <unordered_set>
#include <vector>

namespace neurostrike {

struct LogicGridQuestion {
    std::string id;
    int difficulty = 1;
    std::string clue1;
    std::string clue2;
    std::string question;
    std::array<std::string, 4> options;
    int correctIndex = 0;
};

/**
 * Hand-checked logic-grid puzzle loaded from JSON with exactly one valid answer per question.
 */
class LogicGridPuzzle : public Puzzle {
public:
    static constexpr int kPanelW = 580;
    static constexpr int kPanelH = 380;

    bool loadBank(const std::string& path, std::string& outError);
    void setQuestions(std::vector<LogicGridQuestion> bank);

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::LogicGrid; }
    std::string title() const override { return "UPGRADE: LOGIC GRID"; }
    std::string instructions() const override {
        return "PICK THE ONE VALID OPTION (KEYS 1-4 OR CLICK)";
    }

    std::string questionId() const override { return current_.id; }
    void setUsedQuestionIds(const std::unordered_set<std::string>* usedIds) override {
        usedIds_ = usedIds;
    }

    const LogicGridQuestion& currentQuestion() const { return current_; }
    const std::vector<LogicGridQuestion>& bank() const { return bank_; }

private:
    void chooseOption(int idx);

    std::vector<LogicGridQuestion> bank_;
    LogicGridQuestion current_;
    const std::unordered_set<std::string>* usedIds_ = nullptr;

    float totalTime_ = 40.0f;
    float remainingTime_ = 40.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;
};

}  // namespace neurostrike
