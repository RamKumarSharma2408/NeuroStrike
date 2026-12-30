#pragma once

#include "puzzle/Puzzle.hpp"

#include <string>
#include <unordered_set>

namespace neurostrike {

/**
 * Procedurally generated multi-step integer arithmetic upgrade puzzle.
 */
class ArithmeticPuzzle : public Puzzle {
public:
    static constexpr int kPanelW = 540;
    static constexpr int kPanelH = 290;

    void start(int difficulty) override;
    void handleInput(const PuzzleInput& input) override;
    void update(float dt) override;
    PuzzleStatus status() const override { return status_; }

    float remainingTime() const override { return remainingTime_; }
    float totalTime() const override { return totalTime_; }
    void setRemainingTime(float seconds) override { remainingTime_ = seconds; }

    MissionPuzzleType type() const override { return MissionPuzzleType::Arithmetic; }
    std::string title() const override { return "UPGRADE: ARITHMETIC"; }
    std::string instructions() const override {
        return "TYPE INTEGER ANSWER AND PRESS ENTER";
    }

    std::string questionId() const override { return questionId_; }
    void setUsedQuestionIds(const std::unordered_set<std::string>* usedIds) override {
        usedIds_ = usedIds;
    }

    const std::string& prompt() const { return prompt_; }
    const std::string& typedAnswer() const { return typedAnswer_; }
    int expectedAnswer() const { return expectedAnswer_; }

private:
    void submitAnswer();

    const std::unordered_set<std::string>* usedIds_ = nullptr;
    std::string questionId_;
    std::string prompt_;
    std::string typedAnswer_;
    int expectedAnswer_ = 0;

    float totalTime_ = 30.0f;
    float remainingTime_ = 30.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;
};

}  // namespace neurostrike
