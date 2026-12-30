#include "puzzle/ArithmeticPuzzle.hpp"

#include <algorithm>
#include <cctype>

namespace neurostrike {

void ArithmeticPuzzle::start(int difficulty) {
    const int tier = std::clamp(difficulty, 1, 3);
    totalTime_ = (tier == 1) ? 30.0f : (tier == 2 ? 25.0f : 22.0f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;
    typedAnswer_.clear();

    // Find the first unused procedural question ID for this difficulty tier
    int seed = 0;
    for (int i = 0; i < 200; ++i) {
        const std::string candidate = "arith_t" + std::to_string(tier) + "_" + std::to_string(i);
        if (usedIds_ == nullptr || usedIds_->find(candidate) == usedIds_->end()) {
            seed = i;
            questionId_ = candidate;
            break;
        }
    }
    if (questionId_.empty()) {
        questionId_ = "arith_t" + std::to_string(tier) + "_fallback";
    }

    if (tier == 1) {
        const int a = 4 + (seed * 3) % 9;
        const int b = 3 + (seed * 5) % 8;
        const int c = 5 + (seed * 7) % 15;
        expectedAnswer_ = a * b + c;
        prompt_ = "COMPUTE: " + std::to_string(a) + " X " + std::to_string(b) + " + " + std::to_string(c);
    } else if (tier == 2) {
        const int a = 6 + (seed * 5) % 9;
        const int b = 4 + (seed * 3) % 7;
        const int c = 2 + (seed * 7) % 6;
        const int d = 3 + (seed * 2) % 5;
        expectedAnswer_ = (a * b) - (c * d);
        prompt_ = "COMPUTE: (" + std::to_string(a) + " X " + std::to_string(b) + ") - (" +
                  std::to_string(c) + " X " + std::to_string(d) + ")";
    } else {
        const int a = 3 + (seed * 3) % 6;
        const int b = 5 + (seed * 7) % 11;
        const int c = 2 + (seed * 5) % 5;
        const int d = 4 + (seed * 2) % 9;
        expectedAnswer_ = (a + b) * c - d;
        prompt_ = "COMPUTE: (" + std::to_string(a) + " + " + std::to_string(b) + ") X " +
                  std::to_string(c) + " - " + std::to_string(d);
    }
}

void ArithmeticPuzzle::handleInput(const PuzzleInput& input) {
    if (status_ != PuzzleStatus::InProgress) {
        return;
    }

    if (input.key == PuzzleKey::Backspace) {
        if (!typedAnswer_.empty()) {
            typedAnswer_.pop_back();
        }
        return;
    }

    if (input.key == PuzzleKey::Action) {
        submitAnswer();
        return;
    }

    char digit = '\0';
    if (input.key == PuzzleKey::Num1) digit = '1';
    else if (input.key == PuzzleKey::Num2) digit = '2';
    else if (input.key == PuzzleKey::Num3) digit = '3';
    else if (input.key == PuzzleKey::Num4) digit = '4';
    else if (std::isdigit(static_cast<unsigned char>(input.textChar)) ||
             (input.textChar == '-' && typedAnswer_.empty())) {
        digit = input.textChar;
    }

    if (digit != '\0' && typedAnswer_.size() < 8) {
        typedAnswer_.push_back(digit);
    }
}

void ArithmeticPuzzle::submitAnswer() {
    if (typedAnswer_.empty() || typedAnswer_ == "-") {
        return;
    }
    try {
        const int val = std::stoi(typedAnswer_);
        status_ = (val == expectedAnswer_) ? PuzzleStatus::Won : PuzzleStatus::Lost;
    } catch (const std::exception&) {
        status_ = PuzzleStatus::Lost;
    }
}

void ArithmeticPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
