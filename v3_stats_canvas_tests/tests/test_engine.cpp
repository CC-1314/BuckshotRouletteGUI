#include "Chamber.h"
#include "Combatant.h"
#include "GameEngine.h"
#include "Item.h"
#include "StatsManager.h"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int g_passed = 0;

void check(bool cond, const std::string& name) {
    if (!cond) {
        std::cerr << "[FAIL] " << name << "\n";
        std::abort();
    }
    ++g_passed;
    std::cout << "[PASS] " << name << "\n";
}

void testChamberOperations() {
    Chamber chamber;
    chamber.reload(2, 3);
    check(chamber.remainingCount() == 5, "Chamber reload total count");
    check(chamber.liveCount() == 2, "Chamber live shell count");
    check(chamber.blankCount() == 3, "Chamber blank shell count");
    check(!chamber.isEmpty(), "Chamber not empty after reload");

    ShellType frontType = ShellType::Blank;
    check(chamber.inspectFront(frontType), "Inspect front shell succeeds");
    int beforeInspectRemaining = chamber.remainingCount();
    check(beforeInspectRemaining == 5, "Inspect does not consume shell");

    ShellType newType = ShellType::Blank;
    check(chamber.invertFront(newType), "Invert front shell succeeds");
    check(newType != frontType, "Invert flips shell polarity");
    check(chamber.remainingCount() == 5, "Invert keeps total count unchanged");

    ShellType ejected = ShellType::Blank;
    check(chamber.ejectFront(ejected), "Eject front shell succeeds");
    check(ejected == newType, "Ejected shell matches inverted front");
    check(chamber.remainingCount() == 4, "Eject reduces shell count by 1");

    while (!chamber.isEmpty()) {
        ShellType fired = ShellType::Blank;
        check(chamber.fireFront(fired), "Fire remaining shell");
    }
    check(chamber.isEmpty(), "Chamber becomes empty after firing all shells");
    check(!chamber.fireFront(frontType), "Fire on empty chamber returns false");
}

void testCombatantAndItems() {
    Player player("测试玩家", 3);
    Dealer dealer("测试庄家", 3);
    Chamber chamber;
    chamber.reload(1, 1);

    check(player.getHp() == 3 && player.getMaxHp() == 3, "Initial player HP");
    player.takeDamage(10);
    check(player.getHp() == 0 && !player.isAlive(), "Damage clamps HP at 0");

    player.resetForMatch(3);
    check(player.getHp() == 3 && player.isAlive(), "Reset restores HP");

    // 满血时急救酒不可用，受伤后可用并回血
    auto beer = createItem(ItemType::Beer);
    check(!beer->canUse(player, dealer, chamber), "Beer blocked when at full HP");

    player.takeDamage(1);
    int beforeCount = chamber.remainingCount();
    ItemUseResult beerRes = beer->execute(player, dealer, chamber, true);
    check(beerRes.success, "Beer succeeds when damaged and chamber non-empty");
    check(player.getHp() == 3, "Beer heals 1 HP up to maxHp");
    check(chamber.remainingCount() == beforeCount - 1, "Beer ejects 1 shell");

    // 锯管器不可重复叠加
    auto saw = createItem(ItemType::Saw);
    check(saw->canUse(player, dealer, chamber), "Saw usable initially");
    ItemUseResult sawRes1 = saw->execute(player, dealer, chamber, true);
    check(sawRes1.success && player.hasSawBoost(), "Saw enables boost");
    check(!saw->canUse(player, dealer, chamber), "Saw cannot stack when already boosted");

    // 手铐不可重复铐同一目标
    auto cuffs = createItem(ItemType::Handcuffs);
    check(cuffs->canUse(player, dealer, chamber), "Handcuffs usable on uncuffed target");
    ItemUseResult cuffsRes = cuffs->execute(player, dealer, chamber, true);
    check(cuffsRes.success && dealer.isHandcuffed(), "Handcuffs cuffs target");
    check(!cuffs->canUse(player, dealer, chamber), "Handcuffs blocked when target already cuffed");
}

void testStatsManagerPersistenceAndCorruptFile() {
    const std::string corruptFile = "build/test_corrupt_stats.txt";
    const std::string validFile = "build/test_valid_stats.txt";
    const std::string reportFile = "build/test_report.txt";

    {
        std::ofstream bad(corruptFile, std::ios::trunc);
        bad << "INVALID_HEADER 999 -5 abc\n";
    }

    StatsManager stats;
    stats.resetStats(validFile);
    check(!stats.loadFromFile(corruptFile), "Corrupt stats file rejected safely");
    check(stats.getStats().totalMatches == 0, "Stats remain clean after corrupt load");

    stats.recordShot(true, false);
    stats.recordShot(false, true);
    stats.recordItemUse(ItemType::Magnifier);
    stats.recordMatchResult(true, 2, 3, 2, 0);

    check(stats.saveToFile(validFile), "Save valid stats succeeds");
    check(stats.exportReport(reportFile), "Export report succeeds");

    StatsManager reloaded;
    reloaded.resetStats(validFile);
    stats.saveToFile(validFile);
    check(reloaded.loadFromFile(validFile), "Reload valid stats succeeds");
    check(reloaded.getStats().totalMatches == 1, "Total matches persisted");
    check(reloaded.getStats().playerWins == 1, "Player wins persisted");
    check(reloaded.getStats().totalShots == 2, "Total shots persisted");
    check(reloaded.getStats().liveHits == 1, "Live hits persisted");
    check(reloaded.getStats().selfShots == 1, "Self shots persisted");
    check(reloaded.getStats().itemUsage[0] == 1, "Magnifier usage persisted");

    std::remove(corruptFile.c_str());
    std::remove(validFile.c_str());
    std::remove(reportFile.c_str());
}

void testGameEngineBoundsAndInvalidActions() {
    GameEngine engine;
    engine.startNewMatch(4, 1);
    check(engine.getPhase() == TurnPhase::PlayerTurn, "Match starts in PlayerTurn");
    check(!engine.playerUseItem(99), "Out-of-range item index rejected");

    // 连续开枪直到对局结束，验证状态机与胜负结算
    int safetySteps = 0;
    while (engine.getPhase() != TurnPhase::RoundOver && safetySteps < 100) {
        if (engine.getPhase() == TurnPhase::PlayerTurn) {
            bool shotOk = engine.playerShoot(TargetSide::Opponent);
            check(shotOk, "Player shoot succeeds during PlayerTurn");
            check(!engine.playerShoot(TargetSide::Opponent), "Double shoot in same non-extra turn blocked");
        } else if (engine.getPhase() == TurnPhase::DealerTurn) {
            bool dealerOk = engine.executeDealerStep();
            check(dealerOk, "Dealer step succeeds during DealerTurn");
        }
        ++safetySteps;
    }

    check(safetySteps < 100, "Match terminates without infinite loop");
    check(engine.getPhase() == TurnPhase::RoundOver, "Match reaches RoundOver");
    check(!engine.getWinnerText().empty(), "Winner text populated on RoundOver");
    check(!engine.playerShoot(TargetSide::Opponent), "Shooting after RoundOver rejected");
    check(!engine.playerUseItem(0), "Using item after RoundOver rejected");
}

} // namespace

int main() {
    testChamberOperations();
    testCombatantAndItems();
    testStatsManagerPersistenceAndCorruptFile();
    testGameEngineBoundsAndInvalidActions();

    std::cout << "\n全部单元测试通过！共通过断言检查: " << g_passed << " 项。\n";
    return 0;
}