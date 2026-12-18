#pragma once
#include "Shell.h"
#include <random>
#include <vector>

class Chamber {
public:
    Chamber();
    void reload(int liveCount, int blankCount);
    bool fireFront(ShellType& outType);
    bool isEmpty() const noexcept;
    int remainingCount() const noexcept;
    int liveCount() const noexcept;
    int blankCount() const noexcept;
private:
    std::vector<Shell> shells_;
    std::mt19937 rng_;
};