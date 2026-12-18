#include "Combatant.h"
#include "Chamber.h"
#include <algorithm>

Combatant::Combatant(std::string name, int maxHp)
    : name_(std::move(name)),
      hp_(maxHp > 0 ? maxHp : 1),
      maxHp_(maxHp > 0 ? maxHp : 1),
      handcuffed_(false),
      sawBoost_(false) {}

const std::string& Combatant::getName() const noexcept {
    return name_;
}

int Combatant::getHp() const noexcept {
    return hp_;
}

int Combatant::getMaxHp() const noexcept {
    return maxHp_;
}

bool Combatant::isAlive() const noexcept {
    return hp_ > 0;
}

bool Combatant::isHandcuffed() const noexcept {
    return handcuffed_;
}

void Combatant::setHandcuffed(bool cuffed) noexcept {
    handcuffed_ = cuffed;
}

bool Combatant::hasSawBoost() const noexcept {
    return sawBoost_;
}

void Combatant::setSawBoost(bool boosted) noexcept {
    sawBoost_ = boosted;
}

void Combatant::takeDamage(int damage) noexcept {
    if (damage <= 0) {
        return;
    }
    hp_ = std::max(0, hp_ - damage);
}

void Combatant::heal(int amount) noexcept {
    if (amount <= 0) {
        return;
    }
    hp_ = std::min(maxHp_, hp_ + amount);
}

void Combatant::resetForMatch(int maxHp) noexcept {
    maxHp_ = (maxHp > 0) ? maxHp : 1;
    hp_ = maxHp_;
    handcuffed_ = false;
    sawBoost_ = false;
    items_.clear();
}

void Combatant::addItem(ItemType item, size_t maxItems) {
    if (items_.size() < maxItems) {
        items_.push_back(item);
    }
}

bool Combatant::removeItemAt(size_t index, ItemType& outItem) {
    if (index >= items_.size()) {
        return false;
    }
    outItem = items_[index];
    items_.erase(items_.begin() + static_cast<ptrdiff_t>(index));
    return true;
}

const std::vector<ItemType>& Combatant::getItems() const noexcept {
    return items_;
}

void Combatant::clearItems() noexcept {
    items_.clear();
}

Player::Player(std::string name, int maxHp)
    : Combatant(std::move(name), maxHp) {}

std::string Player::roleTag() const {
    return "人类玩家";
}

Dealer::Dealer(std::string name, int maxHp)
    : Combatant(std::move(name), maxHp) {}

std::string Dealer::roleTag() const {
    return "恶魔庄家";
}

bool Dealer::chooseItemToUse(const Chamber& chamber, size_t& outIndex) const noexcept {
    if (items_.empty() || chamber.remainingCount() <= 0) {
        return false;
    }

    int total = chamber.remainingCount();
    double liveRatio = static_cast<double>(chamber.liveCount()) / static_cast<double>(total);

    for (size_t i = 0; i < items_.size(); ++i) {
        ItemType type = items_[i];
        if (type == ItemType::Beer && hp_ < maxHp_ && liveRatio >= 0.65 && total > 1) {
            outIndex = i;
            return true;
        }
        if (type == ItemType::Saw && !sawBoost_ && liveRatio >= 0.5) {
            outIndex = i;
            return true;
        }
        if (type == ItemType::Ejector && liveRatio >= 0.75 && total > 1) {
            outIndex = i;
            return true;
        }
        if (type == ItemType::Handcuffs && !handcuffed_ && liveRatio >= 0.5) {
            outIndex = i;
            return true;
        }
        if (type == ItemType::Inverter && liveRatio >= 0.75 && total > 1) {
            outIndex = i;
            return true;
        }
        if (type == ItemType::Magnifier && total >= 2) {
            outIndex = i;
            return true;
        }
    }
    return false;
}

TargetSide Dealer::chooseTarget(const Chamber& chamber) const noexcept {
    if (chamber.remainingCount() <= 0) {
        return TargetSide::Opponent;
    }
    int total = chamber.remainingCount();
    int live = chamber.liveCount();
    int blank = chamber.blankCount();

    if (blank > live && blank * 2 >= total) {
        return TargetSide::Self;
    }
    return TargetSide::Opponent;
}