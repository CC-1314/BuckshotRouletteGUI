#include "Shell.h"

Shell::Shell(ShellType type)
    : type_(type), inspected_(false) {}

ShellType Shell::getType() const noexcept {
    return type_;
}

bool Shell::isLive() const noexcept {
    return type_ == ShellType::Live;
}

bool Shell::isInspected() const noexcept {
    return inspected_;
}

void Shell::markInspected() noexcept {
    inspected_ = true;
}