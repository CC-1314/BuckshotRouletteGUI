#pragma once

#include "Chamber.h"
#include "Combatant.h"
#include "GameTypes.h"
#include "StatsManager.h"
#include <random>
#include <string>
#include <vector>

struct LastShotFeedback {
    bool active = false;
    bool isLive = false;
    bool aimedAtPlayer = false;
    int damageDealt = 0;
    std::string headline;
};

class GameEngine {
public:
    GameEngine();

    void startNewMatch(int maxHp = 4, int difficulty = 1);
    bool playerUseItem(size_t itemIndex);
    bool playerShoot(TargetSide target);
    bool executeDealerStep();

    void resetStats();
    bool exportStatsReport(const std::string& filePath = "battle_report.txt") const;
    const StatsManager& getStatsManager() const noexcept;
    const MatchStats& getStats() const noexcept;

    TurnPhase getPhase() const noexcept;
    int getRoundNumber() const noexcept;
    int getDifficulty() const noexcept;
    const Player& getPlayer() const noexcept;
    const Dealer& getDealer() const noexcept;
    const Chamber& getChamber() const noexcept;
    const std::vector<std::string>& getLogs() const noexcept;
    const LastShotFeedback& getLastShotFeedback() const noexcept;
    std::string getWinnerText() const;
    std::string getItemDescription(ItemType type) const;

private:
    void reloadChamberForRound();
    void grantRandomItems(Combatant& actor, int count);
    bool applyItemEffect(Combatant& user, Combatant& target, ItemType item);
    void resolveShot(Combatant& shooter, Combatant& target, TargetSide aim);
    void checkRoundEndAndAdvanceTurn(bool grantExtraTurnToShooter);
    void appendLog(const std::string& line);

    Player player_;
    Dealer dealer_;
    Chamber chamber_;
    StatsManager statsManager_;
    TurnPhase phase_;
    int roundNumber_;
    int difficulty_;
    bool matchCounted_;
    LastShotFeedback lastShot_;
    std::vector<std::string> logs_;
    std::mt19937 rng_;
};