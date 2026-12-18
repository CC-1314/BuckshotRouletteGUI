#pragma once

#include "GameTypes.h"
#include <array>
#include <string>
#include <vector>

struct BattleHistoryEntry {
    int matchIndex = 0;
    int difficulty = 1;
    int rounds     = 1;
    bool playerWon = false;
    int playerHp   = 0;
    int dealerHp   = 0;
};

struct MatchStats {
    int totalMatches  = 0;
    int playerWins    = 0;
    int dealerWins    = 0;
    int winStreak     = 0;
    int bestStreak    = 0;
    int totalShots    = 0;
    int liveHits      = 0;
    int selfShots     = 0;
    std::array<int, 6> itemUsage{{0, 0, 0, 0, 0, 0}};
};

class StatsManager {
public:
    StatsManager();

    void recordShot(bool isLive, bool isSelfTarget) noexcept;
    void recordItemUse(ItemType type) noexcept;
    void recordMatchResult(bool playerWon, int difficulty, int rounds, int playerHp, int dealerHp);
    void resetStats(const std::string& filePath = "stats.txt");

    bool loadFromFile(const std::string& filePath = "stats.txt");
    bool saveToFile(const std::string& filePath = "stats.txt") const;
    bool exportReport(const std::string& filePath = "battle_report.txt") const;

    const MatchStats& getStats() const noexcept;
    const std::vector<BattleHistoryEntry>& getHistory() const noexcept;
    double getWinRatePercent() const noexcept;
    std::string buildSummaryText() const;

private:
    void appendHistory(const BattleHistoryEntry& entry);

    MatchStats stats_;
    std::vector<BattleHistoryEntry> history_;
};