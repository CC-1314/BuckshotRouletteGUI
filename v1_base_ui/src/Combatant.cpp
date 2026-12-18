#include "Combatant.h"
#include <algorithm>

Combatant::Combatant(std::string name, int maxHp)
    : name_(std::move(name)), hp_(maxHp), maxHp_(maxHp) {}

const std::string& Combatant::getName() const noexcept { return name_; }
int Combatant::getHp() const noexcept { return hp_; }
int Combatant::getMaxHp() const noexcept { return maxHp_; }
bool Combatant::isAlive() const noexcept { return hp_ > 0; }

void Combatant::takeDamage(int dmg) noexcept {
    if (dmg > 0) hp_ = std::max(0, hp_ - dmg);
}

void Combatant::reset(int maxHp) noexcept {
    maxHp_ = maxHp;
    hp_ = maxHp;
    items_.clear();
}

void Combatant::addItem(ItemType item) {
    if (items_.size() < 4) items_.push_back(item);
}

bool Combatant::removeItemAt(size_t idx, ItemType& outItem) {
    if (idx >= items_.size()) return false;
    outItem = items_[idx];
    items_.erase(items_.begin() + static_cast<ptrdiff_t>(idx));
    return true;
}

const std::vector<ItemType>& Combatant::getItems() const noexcept { return items_; }

Player::Player(std::string name, int maxHp) : Combatant(std::move(name), maxHp) {}
Dealer::Dealer(std::string name, int maxHp) : Combatant(std::move(name), maxHp) {}