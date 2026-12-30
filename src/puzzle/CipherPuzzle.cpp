#include "puzzle/CipherPuzzle.hpp"

#include <algorithm>
#include <array>
#include <cctype>

namespace neurostrike {

namespace {

std::string caesarEncode(const std::string& word, int shift) {
    std::string out = word;
    for (char& ch : out) {
        if (ch >= 'A' && ch <= 'Z') {
            ch = static_cast<char>('A' + ((ch - 'A' + shift) % 26));
        }
    }
    return out;
}

}  // namespace

void CipherPuzzle::start(int difficulty) {
    const int tier = std::clamp(difficulty, 1, 3);
    totalTime_ = (tier == 1) ? 35.0f : (tier == 2 ? 30.0f : 25.0f);
    remainingTime_ = totalTime_;
    status_ = PuzzleStatus::InProgress;
    typedAnswer_.clear();

    constexpr std::array<const char*, 12> kWords = {
        "ALPHA", "BREACH", "CIPHER", "DECOY",
        "FALCON", "GHOST", "MATRIX", "ORBIT",
        "PULSE", "RADAR", "STEALTH", "VECTOR"
    };

    int seed = 0;
    for (int i = 0; i < 100; ++i) {
        const std::string candidate = "cipher_t" + std::to_string(tier) + "_" + std::to_string(i);
        if (usedIds_ == nullptr || usedIds_->find(candidate) == usedIds_->end()) {
            seed = i;
            questionId_ = candidate;
            break;
        }
    }
    if (questionId_.empty()) {
        questionId_ = "cipher_t" + std::to_string(tier) + "_fallback";
    }

    expectedWord_ = kWords[static_cast<size_t>(seed) % kWords.size()];
    const int shift = 1 + ((seed + tier) % 6);
    const std::string encoded = caesarEncode(expectedWord_, shift);

    prompt_ = "SHIFT -" + std::to_string(shift) + ": " + encoded;
}

void CipherPuzzle::handleInput(const PuzzleInput& input) {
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

    if (std::isalpha(static_cast<unsigned char>(input.textChar)) && typedAnswer_.size() < 12) {
        typedAnswer_.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(input.textChar))));
    }
}

void CipherPuzzle::submitAnswer() {
    if (typedAnswer_.empty()) {
        return;
    }
    status_ = (typedAnswer_ == expectedWord_) ? PuzzleStatus::Won : PuzzleStatus::Lost;
}

void CipherPuzzle::update(float dt) {
    if (status_ != PuzzleStatus::InProgress || dt <= 0.0f) {
        return;
    }
    remainingTime_ = std::max(0.0f, remainingTime_ - dt);
    if (remainingTime_ <= 0.0f) {
        status_ = PuzzleStatus::TimedOut;
    }
}

}  // namespace neurostrike
