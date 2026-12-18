#pragma once
#include "GameTypes.h"
#include <string>
#include <vector>

class Combatant {
public:
    Combatant(std::string name, int maxHp);
    virtual ~Combatant() = default;
    const std::string& getName() const noexcept;
    int getHp() const noexcept;
    int getMaxHp() const noexcept;
    bool isAlive() const noexcept;
    void takeDamage(int dmg) noexcept;
    void reset(int maxHp) noexcept;
    void addItem(ItemType item);
    bool removeItemAt(size_t idx, ItemType& outItem);
    const std::vector<ItemType>& getItems() const noexcept;
protected:
    std::string name_;
    int hp_;
    int maxHp_;
    std::vector<ItemType> items_;
};

class Player : public Combatant {
public:
    explicit Player(std::string name = "鐜╁", int maxHp = 4);
};

class Dealer : public Combatant {
public:
    explicit Dealer(std::string name = "搴勫", int maxHp = 4);
};