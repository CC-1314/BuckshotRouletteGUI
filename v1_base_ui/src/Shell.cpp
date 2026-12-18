#include "Shell.h"

Shell::Shell(ShellType type) : type_(type) {}
ShellType Shell::getType() const noexcept { return type_; }
bool Shell::isLive() const noexcept { return type_ == ShellType::Live; }