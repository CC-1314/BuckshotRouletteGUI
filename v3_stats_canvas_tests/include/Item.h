#pragma once

#include "GameTypes.h"
#include <memory>
#include <string>

class Chamber;
class Combatant;

struct ItemUseResult {
    bool success = false;
    std::string message;
};

class Item {
public:
    Item(ItemType type, std::string name, std::string description);
    virtual ~Item() = default;

    ItemType getType() const noexcept;
    const std::string& getName() const noexcept;
    const std::string& getDescription() const noexcept;

    virtual bool canUse(const Combatant& user, const Combatant& target, const Chamber& chamber) const noexcept = 0;
    virtual ItemUseResult execute(Combatant& user, Combatant& target, Chamber& chamber, bool isPlayerUser) = 0;

protected:
    ItemType type_;
    std::string name_;
    std::string description_;
};

std::unique_ptr<Item> createItem(ItemType type);