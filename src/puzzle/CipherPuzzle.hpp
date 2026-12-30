#pragma once

#include "puzzle/Puzzle.hpp"

#include <string>
#include <unordered_set>

namespace neurostrike {

/**
 * Procedurally generated Caesar-cipher decoding upgrade puzzle.
 */
class CipherPuzzle : public Puzzle {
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

    MissionPuzzleType type() const override { return MissionPuzzleType::Cipher; }
    std::string title() const override { return "UPGRADE: CIPHER"; }
    std::string instructions() const override {
        return "DECODE WORD (TYPE A-Z) AND PRESS ENTER";
    }

    std::string questionId() const override { return questionId_; }
    void setUsedQuestionIds(const std::unordered_set<std::string>* usedIds) override {
        usedIds_ = usedIds;
    }

    const std::string& prompt() const { return prompt_; }
    const std::string& typedAnswer() const { return typedAnswer_; }
    const std::string& expectedWord() const { return expectedWord_; }

private:
    void submitAnswer();

    const std::unordered_set<std::string>* usedIds_ = nullptr;
    std::string questionId_;
    std::string prompt_;
    std::string typedAnswer_;
    std::string expectedWord_;

    float totalTime_ = 35.0f;
    float remainingTime_ = 35.0f;
    PuzzleStatus status_ = PuzzleStatus::InProgress;
};

}  // namespace neurostrike
