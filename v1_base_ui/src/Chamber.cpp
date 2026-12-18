#include "Chamber.h"
#include <algorithm>

Chamber::Chamber() {
    std::random_device rd;
    rng_.seed(rd());
}

void Chamber::reload(int liveCount, int blankCount) {
    shells_.clear();
    if (liveCount < 1) liveCount = 1;
    if (blankCount < 1) blankCount = 1;
    for (int i = 0; i < liveCount; ++i) shells_.emplace_back(ShellType::Live);
    for (int i = 0; i < blankCount; ++i) shells_.emplace_back(ShellType::Blank);
    std::shuffle(shells_.begin(), shells_.end(), rng_);
}

bool Chamber::fireFront(ShellType& outType) {
    if (shells_.empty()) return false;
    outType = shells_.front().getType();
    shells_.erase(shells_.begin());
    return true;
}

bool Chamber::isEmpty() const noexcept { return shells_.empty(); }
int Chamber::remainingCount() const noexcept { return static_cast<int>(shells_.size()); }
int Chamber::liveCount() const noexcept {
    int c = 0;
    for (const auto& s : shells_) if (s.isLive()) ++c;
    return c;
}
int Chamber::blankCount() const noexcept { return remainingCount() - liveCount(); }