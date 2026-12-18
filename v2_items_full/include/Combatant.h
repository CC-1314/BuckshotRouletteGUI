#pragma once

#include "GameTypes.h"
#include <string>
#include <vector>

class Chamber;

class Combatant {
public:
    Combatant(std::string name, int maxHp);
    virtual ~Combatant() = default;

    const std::string& getName() const noexcept;
    int getHp() const noexcept;
    int getMaxHp() const noexcept;
    bool isAlive() const noexcept;

    bool isHandcuffed() const noexcept;
    void setHandcuffed(bool cuffed) noexcept;

    bool hasSawBoost() const noexcept;
    void setSawBoost(bool boosted) noexcept;

    void takeDamage(int damage) noexcept;
    void heal(int amount) noexcept;
    void resetForMatch(int maxHp) noexcept;

    void addItem(ItemType item, size_t maxItems = 4);
    bool removeItemAt(size_t index, ItemType& outItem);
    const std::vector<ItemType>& getItems() const noexcept;
    void clearItems() noexcept;

    virtual std::string roleTag() const = 0;

protected:
    std::string name_;
    int hp_;
    int maxHp_;
    bool handcuffed_;
    bool sawBoost_;
    std::vector<ItemType> items_;
};

class Player : public Combatant {
public:
    explicit Player(std::string name = "玩家", int maxHp = 4);
    std::string roleTag() const override;
};

class Dealer : public Combatant {
public:
    explicit Dealer(std::string name = "庄家", int maxHp = 4);
    std::string roleTag() const override;

    bool chooseItemToUse(const Chamber& chamber, size_t& outIndex) const noexcept;
    TargetSide chooseTarget(const Chamber& chamber) const noexcept;
};