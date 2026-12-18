#include "Chamber.h"
#include <algorithm>

Chamber::Chamber() {
    std::random_device rd;
    rng_.seed(rd());
}

void Chamber::reload(int liveCount, int blankCount) {
    shells_.clear();
    if (liveCount < 0) liveCount = 0;
    if (blankCount < 0) blankCount = 0;
    if (liveCount + blankCount == 0) {
        liveCount = 1;
        blankCount = 1;
    }

    shells_.reserve(static_cast<size_t>(liveCount + blankCount));
    for (int i = 0; i < liveCount; ++i) {
        shells_.emplace_back(ShellType::Live);
    }
    for (int i = 0; i < blankCount; ++i) {
        shells_.emplace_back(ShellType::Blank);
    }

    std::shuffle(shells_.begin(), shells_.end(), rng_);
}

bool Chamber::inspectFront(ShellType& outType) {
    if (shells_.empty()) {
        return false;
    }
    shells_.front().markInspected();
    outType = shells_.front().getType();
    return true;
}

bool Chamber::ejectFront(ShellType& outType) {
    if (shells_.empty()) {
        return false;
    }
    outType = shells_.front().getType();
    shells_.erase(shells_.begin());
    return true;
}

bool Chamber::fireFront(ShellType& outType) {
    if (shells_.empty()) {
        return false;
    }
    outType = shells_.front().getType();
    shells_.erase(shells_.begin());
    return true;
}

bool Chamber::invertFront(ShellType& outNewType) {
    if (shells_.empty()) {
        return false;
    }
    bool wasInspected = shells_.front().isInspected();
    ShellType nextType = (shells_.front().getType() == ShellType::Live) ? ShellType::Blank : ShellType::Live;
    shells_.front() = Shell(nextType);
    if (wasInspected) {
        shells_.front().markInspected();
    }
    outNewType = nextType;
    return true;
}

bool Chamber::isEmpty() const noexcept {
    return shells_.empty();
}

int Chamber::remainingCount() const noexcept {
    return static_cast<int>(shells_.size());
}

int Chamber::liveCount() const noexcept {
    int count = 0;
    for (const auto& s : shells_) {
        if (s.isLive()) {
            ++count;
        }
    }
    return count;
}

int Chamber::blankCount() const noexcept {
    return remainingCount() - liveCount();
}