#pragma once

#include <string>

enum class ShellType {
    Blank = 0, // 空包弹
    Live  = 1  // 实弹
};

enum class TargetSide {
    Opponent = 0, // 向对方开枪
    Self     = 1  // 向自己开枪
};

enum class TurnPhase {
    PlayerTurn = 0, // 玩家回合
    DealerTurn = 1, // 庄家回合
    RoundOver  = 2  // 本局结束
};

enum class ItemType {
    Magnifier = 0, // 放大镜：查看当前弹仓第一发类型
    Ejector   = 1, // 退弹器：退掉并销毁当前弹仓第一发
    Saw       = 2, // 锯管器：本发若开出实弹，伤害 +1
    Handcuffs = 3, // 手铐：跳过对方下一次完整行动
    Beer      = 4, // 急救酒：退掉第一发并恢复 1 点生命（不超过上限）
    Inverter  = 5  // 反转器：翻转当前弹仓第一发的实弹/空包弹属性
};

inline std::string shellTypeToString(ShellType type) {
    return (type == ShellType::Live) ? "实弹" : "空包弹";
}

inline std::string itemTypeToString(ItemType type) {
    switch (type) {
        case ItemType::Magnifier: return "放大镜";
        case ItemType::Ejector:   return "退弹器";
        case ItemType::Saw:       return "锯管器";
        case ItemType::Handcuffs: return "手铐";
        case ItemType::Beer:      return "急救酒";
        case ItemType::Inverter:  return "反转器";
        default:                  return "未知道具";
    }
}