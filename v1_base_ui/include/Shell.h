#pragma once
#include "GameTypes.h"

class Shell {
public:
    explicit Shell(ShellType type);
    ShellType getType() const noexcept;
    bool isLive() const noexcept;
private:
    ShellType type_;
};