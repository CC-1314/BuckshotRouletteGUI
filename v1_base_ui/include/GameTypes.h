#pragma once
#include <string>

enum class ShellType { Blank = 0, Live = 1 };
enum class TargetSide { Opponent = 0, Self = 1 };
enum class TurnPhase { PlayerTurn = 0, DealerTurn = 1, RoundOver = 2 };
enum class ItemType { Magnifier = 0, Ejector = 1, Saw = 2, Handcuffs = 3 };

inline std::string shellTypeToString(ShellType t) {
    return (t == ShellType::Live) ? "\u5b9e\u5f39" : "\u7a7a\u5305\u5f39";
}

inline std::string itemTypeToString(ItemType t) {
    switch (t) {
        case ItemType::Magnifier: return "\u653e\u5927\u955c";
        case ItemType::Ejector:   return "\u9000\u5f39\u5668";
        case ItemType::Saw:       return "\u952f\u7ba1\u5668";
        case ItemType::Handcuffs: return "\u624b\u949d";
        default:                  return "\u9053\u5177";
    }
}