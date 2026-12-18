#include "Item.h"
#include "Chamber.h"
#include "Combatant.h"

namespace {

class MagnifierItem final : public Item {
public:
    MagnifierItem()
        : Item(ItemType::Magnifier, "放大镜", "查看当前弹仓第一发是实弹还是空包弹") {}

    bool canUse(const Combatant&, const Combatant&, const Chamber& chamber) const noexcept override {
        return !chamber.isEmpty();
    }

    ItemUseResult execute(Combatant& user, Combatant&, Chamber& chamber, bool isPlayerUser) override {
        ShellType front = ShellType::Blank;
        if (!chamber.inspectFront(front)) {
            return {false, user.getName() + " 想使用放大镜，但弹仓已空。"};
        }
        if (isPlayerUser) {
            return {true, "【放大镜】你查验了当前弹药：是【" + shellTypeToString(front) + "】。"};
        }
        return {true, "【放大镜】" + user.getName() + " 查验了当前弹仓第一发。"};
    }
};

class EjectorItem final : public Item {
public:
    EjectorItem()
        : Item(ItemType::Ejector, "退弹器", "退掉并销毁当前弹仓第一发弹药") {}

    bool canUse(const Combatant&, const Combatant&, const Chamber& chamber) const noexcept override {
        return !chamber.isEmpty();
    }

    ItemUseResult execute(Combatant& user, Combatant&, Chamber& chamber, bool) override {
        ShellType ejected = ShellType::Blank;
        if (!chamber.ejectFront(ejected)) {
            return {false, user.getName() + " 想使用退弹器，但弹仓已空。"};
        }
        return {true, "【退弹器】" + user.getName() + " 退掉了当前弹药（" + shellTypeToString(ejected) + "）。"};
    }
};

class SawItem final : public Item {
public:
    SawItem()
        : Item(ItemType::Saw, "锯管器", "锯短枪管，本发若开出实弹伤害 +1") {}

    bool canUse(const Combatant& user, const Combatant&, const Chamber& chamber) const noexcept override {
        return !chamber.isEmpty() && !user.hasSawBoost();
    }

    ItemUseResult execute(Combatant& user, Combatant&, Chamber&, bool) override {
        user.setSawBoost(true);
        return {true, "【锯管器】" + user.getName() + " 锯短了枪管，本发若命中实弹伤害 +1。"};
    }
};

class HandcuffsItem final : public Item {
public:
    HandcuffsItem()
        : Item(ItemType::Handcuffs, "手铐", "铐住对方，跳过其下一次完整行动") {}

    bool canUse(const Combatant&, const Combatant& target, const Chamber&) const noexcept override {
        return !target.isHandcuffed();
    }

    ItemUseResult execute(Combatant& user, Combatant& target, Chamber&, bool) override {
        target.setHandcuffed(true);
        return {true, "【手铐】" + user.getName() + " 拷住了 " + target.getName() + "，对方下一次行动将被跳过。"};
    }
};

class BeerItem final : public Item {
public:
    BeerItem()
        : Item(ItemType::Beer, "急救酒", "退掉当前第一发弹药，并恢复 1 点生命值（不超过上限）") {}

    bool canUse(const Combatant& user, const Combatant&, const Chamber& chamber) const noexcept override {
        return !chamber.isEmpty() && (user.getHp() < user.getMaxHp());
    }

    ItemUseResult execute(Combatant& user, Combatant&, Chamber& chamber, bool) override {
        ShellType ejected = ShellType::Blank;
        if (!chamber.ejectFront(ejected)) {
            return {false, user.getName() + " 想喝下急救酒，但弹仓已空。"};
        }
        user.heal(1);
        return {true, "【急救酒】" + user.getName() + " 退掉了一发（" + shellTypeToString(ejected) +
                      "）并恢复 1 点生命（当前 " + std::to_string(user.getHp()) + "/" +
                      std::to_string(user.getMaxHp()) + "）。"};
    }
};

class InverterItem final : public Item {
public:
    InverterItem()
        : Item(ItemType::Inverter, "反转器", "翻转当前弹仓第一发弹药的实弹/空包弹属性") {}

    bool canUse(const Combatant&, const Combatant&, const Chamber& chamber) const noexcept override {
        return !chamber.isEmpty();
    }

    ItemUseResult execute(Combatant& user, Combatant&, Chamber& chamber, bool) override {
        ShellType nextType = ShellType::Blank;
        if (!chamber.invertFront(nextType)) {
            return {false, user.getName() + " 想使用反转器，但弹仓已空。"};
        }
        return {true, "【反转器】" + user.getName() + " 翻转了当前第一发弹药的属性。"};
    }
};

} // namespace

Item::Item(ItemType type, std::string name, std::string description)
    : type_(type), name_(std::move(name)), description_(std::move(description)) {}

ItemType Item::getType() const noexcept {
    return type_;
}

const std::string& Item::getName() const noexcept {
    return name_;
}

const std::string& Item::getDescription() const noexcept {
    return description_;
}

std::unique_ptr<Item> createItem(ItemType type) {
    switch (type) {
        case ItemType::Magnifier: return std::make_unique<MagnifierItem>();
        case ItemType::Ejector:   return std::make_unique<EjectorItem>();
        case ItemType::Saw:       return std::make_unique<SawItem>();
        case ItemType::Handcuffs: return std::make_unique<HandcuffsItem>();
        case ItemType::Beer:      return std::make_unique<BeerItem>();
        case ItemType::Inverter:  return std::make_unique<InverterItem>();
        default:                  return std::make_unique<MagnifierItem>();
    }
}