#include "StatsManager.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

StatsManager::StatsManager() {
    loadFromFile();
}

void StatsManager::recordShot(bool isLive, bool isSelfTarget) noexcept {
    ++stats_.totalShots;
    if (isLive) {
        ++stats_.liveHits;
    }
    if (isSelfTarget) {
        ++stats_.selfShots;
    }
}

void StatsManager::recordItemUse(ItemType type) noexcept {
    int idx = static_cast<int>(type);
    if (idx >= 0 && idx < static_cast<int>(stats_.itemUsage.size())) {
        ++stats_.itemUsage[static_cast<size_t>(idx)];
    }
}

void StatsManager::recordMatchResult(bool playerWon, int difficulty, int rounds, int playerHp, int dealerHp) {
    ++stats_.totalMatches;
    if (playerWon) {
        ++stats_.playerWins;
        ++stats_.winStreak;
        stats_.bestStreak = std::max(stats_.bestStreak, stats_.winStreak);
    } else {
        ++stats_.dealerWins;
        stats_.winStreak = 0;
    }

    BattleHistoryEntry entry;
    entry.matchIndex = stats_.totalMatches;
    entry.difficulty = std::max(1, std::min(3, difficulty));
    entry.rounds = std::max(1, rounds);
    entry.playerWon = playerWon;
    entry.playerHp = std::max(0, playerHp);
    entry.dealerHp = std::max(0, dealerHp);
    appendHistory(entry);

    saveToFile();
}

void StatsManager::appendHistory(const BattleHistoryEntry& entry) {
    history_.push_back(entry);
    constexpr size_t kMaxHistory = 30;
    if (history_.size() > kMaxHistory) {
        history_.erase(history_.begin(), history_.begin() + static_cast<ptrdiff_t>(history_.size() - kMaxHistory));
    }
}

void StatsManager::resetStats(const std::string& filePath) {
    stats_ = MatchStats{};
    history_.clear();
    saveToFile(filePath);
}

bool StatsManager::loadFromFile(const std::string& filePath) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        return false;
    }

    std::string header;
    if (!(in >> header) || header != "BR_STATS_V2") {
        return false;
    }

    MatchStats loaded;
    if (!(in >> loaded.totalMatches >> loaded.playerWins >> loaded.dealerWins
            >> loaded.winStreak >> loaded.bestStreak >> loaded.totalShots
            >> loaded.liveHits >> loaded.selfShots)) {
        return false;
    }

    for (size_t i = 0; i < loaded.itemUsage.size(); ++i) {
        if (!(in >> loaded.itemUsage[i]) || loaded.itemUsage[i] < 0) {
            return false;
        }
    }

    size_t histCount = 0;
    if (!(in >> histCount)) {
        return false;
    }
    if (histCount > 100) {
        histCount = 100;
    }

    std::vector<BattleHistoryEntry> loadedHist;
    loadedHist.reserve(histCount);
    for (size_t i = 0; i < histCount; ++i) {
        BattleHistoryEntry e;
        int wonFlag = 0;
        if (!(in >> e.matchIndex >> e.difficulty >> e.rounds >> wonFlag >> e.playerHp >> e.dealerHp)) {
            return false;
        }
        e.playerWon = (wonFlag != 0);
        loadedHist.push_back(e);
    }

    if (loaded.totalMatches < 0 || loaded.playerWins < 0 || loaded.dealerWins < 0 ||
        loaded.winStreak < 0 || loaded.bestStreak < 0 || loaded.totalShots < 0 ||
        loaded.liveHits < 0 || loaded.selfShots < 0) {
        return false;
    }

    stats_ = loaded;
    history_ = std::move(loadedHist);
    return true;
}

bool StatsManager::saveToFile(const std::string& filePath) const {
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "BR_STATS_V2\n"
        << stats_.totalMatches << " "
        << stats_.playerWins << " "
        << stats_.dealerWins << " "
        << stats_.winStreak << " "
        << stats_.bestStreak << " "
        << stats_.totalShots << " "
        << stats_.liveHits << " "
        << stats_.selfShots << "\n";

    for (size_t i = 0; i < stats_.itemUsage.size(); ++i) {
        out << stats_.itemUsage[i] << (i + 1 < stats_.itemUsage.size() ? " " : "\n");
    }

    out << history_.size() << "\n";
    for (const auto& e : history_) {
        out << e.matchIndex << " "
            << e.difficulty << " "
            << e.rounds << " "
            << (e.playerWon ? 1 : 0) << " "
            << e.playerHp << " "
            << e.dealerHp << "\n";
    }
    return true;
}

bool StatsManager::exportReport(const std::string& filePath) const {
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << "========================================\n"
        << "      恶魔轮盘赌 - 历史战绩与对局报告\n"
        << "========================================\n"
        << buildSummaryText() << "\n";
    return true;
}

const MatchStats& StatsManager::getStats() const noexcept {
    return stats_;
}

const std::vector<BattleHistoryEntry>& StatsManager::getHistory() const noexcept {
    return history_;
}

double StatsManager::getWinRatePercent() const noexcept {
    if (stats_.totalMatches <= 0) {
        return 0.0;
    }
    return 100.0 * static_cast<double>(stats_.playerWins) / static_cast<double>(stats_.totalMatches);
}

std::string StatsManager::buildSummaryText() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    oss << "【胜负与连胜】\n"
        << "  累计对局: " << stats_.totalMatches << " 场  |  玩家胜: " << stats_.playerWins
        << " 场  |  庄家胜: " << stats_.dealerWins << " 场\n"
        << "  胜率: " << getWinRatePercent() << "%  |  当前连胜: " << stats_.winStreak
        << "  |  最高连胜: " << stats_.bestStreak << "\n\n"
        << "【开枪与博弈数据】\n"
        << "  总开枪次数: " << stats_.totalShots << "  |  实弹命中: " << stats_.liveHits
        << "  |  向自己开枪: " << stats_.selfShots << "\n\n"
        << "【道具使用统计】\n";

    for (int i = 0; i < 6; ++i) {
        ItemType t = static_cast<ItemType>(i);
        oss << "  - " << itemTypeToString(t) << ": " << stats_.itemUsage[static_cast<size_t>(i)] << " 次\n";
    }

    oss << "\n【近期对局记录】\n";
    if (history_.empty()) {
        oss << "  暂无已完成对局记录。\n";
    } else {
        size_t startIdx = (history_.size() > 8) ? (history_.size() - 8) : 0;
        for (size_t i = history_.size(); i > startIdx; --i) {
            const auto& e = history_[i - 1];
            oss << "  #" << e.matchIndex << " [Lv." << e.difficulty << "] "
                << (e.playerWon ? "玩家胜" : "庄家胜")
                << " | 回合轮次: " << e.rounds
                << " | 残血(玩/庄): " << e.playerHp << "/" << e.dealerHp << "\n";
        }
    }
    return oss.str();
}