#pragma once

#include "GameTypes.h"

class Shell {
public:
    explicit Shell(ShellType type);

    ShellType getType() const noexcept;
    bool isLive() const noexcept;
    bool isInspected() const noexcept;
    void markInspected() noexcept;

private:
    ShellType type_;
    bool inspected_;
};