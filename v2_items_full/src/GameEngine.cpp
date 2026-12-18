#include "GameEngine.h"
#include "Item.h"
#include <sstream>

GameEngine::GameEngine()
    : player_("玩家", 4),
      dealer_("庄家", 4),
      phase_(TurnPhase::PlayerTurn),
      roundNumber_(1),
      difficulty_(1),
      matchCounted_(false) {
    std::random_device rd;
    rng_.seed(rd());
    startNewMatch(4, 1);
}

void GameEngine::startNewMatch(int maxHp, int difficulty) {
    difficulty_ = (difficulty < 1) ? 1 : ((difficulty > 3) ? 3 : difficulty);
    int hp = (maxHp < 2) ? 2 : ((maxHp > 8) ? 8 : maxHp);

    player_.resetForMatch(hp);
    dealer_.resetForMatch(hp);
    logs_.clear();
    roundNumber_ = 1;
    phase_ = TurnPhase::PlayerTurn;
    matchCounted_ = false;
    lastShot_ = LastShotFeedback{};

    appendLog("=== 新对局开始（难度 Lv." + std::to_string(difficulty_) + "，初始生命 " + std::to_string(hp) + "）===");
    reloadChamberForRound();
}

void GameEngine::reloadChamberForRound() {
    std::uniform_int_distribution<int> liveDist(1, 2 + difficulty_);
    std::uniform_int_distribution<int> blankDist(1, 3);

    int live = liveDist(rng_);
    int blank = blankDist(rng_);
    chamber_.reload(live, blank);

    int itemCount = 1 + (difficulty_ >= 2 ? 1 : 0);
    grantRandomItems(player_, itemCount);
    grantRandomItems(dealer_, itemCount);

    appendLog("[第 " + std::to_string(roundNumber_) + " 轮装填] 共 " +
              std::to_string(chamber_.remainingCount()) + " 发：实弹 " +
              std::to_string(chamber_.liveCount()) + " 发，空包弹 " +
              std::to_string(chamber_.blankCount()) + " 发。");
    ++roundNumber_;
}

void GameEngine::grantRandomItems(Combatant& actor, int count) {
    std::uniform_int_distribution<int> itemDist(0, 5);
    for (int i = 0; i < count; ++i) {
        ItemType type = static_cast<ItemType>(itemDist(rng_));
        actor.addItem(type);
    }
}

bool GameEngine::applyItemEffect(Combatant& user, Combatant& target, ItemType item) {
    std::unique_ptr<Item> itemObj = createItem(item);
    bool isPlayerUser = (&user == &player_);

    if (!itemObj->canUse(user, target, chamber_)) {
        appendLog(user.getName() + " 当前无法使用【" + itemObj->getName() + "】。");
        return false;
    }

    ItemUseResult res = itemObj->execute(user, target, chamber_, isPlayerUser);
    if (!res.message.empty()) {
        appendLog(res.message);
    }

    if (res.success) {
        statsManager_.recordItemUse(item);
        if ((item == ItemType::Ejector || item == ItemType::Beer) && chamber_.isEmpty()) {
            reloadChamberForRound();
        }
    }
    return res.success;
}

bool GameEngine::playerUseItem(size_t itemIndex) {
    if (phase_ != TurnPhase::PlayerTurn) {
        return false;
    }
    const auto& items = player_.getItems();
    if (itemIndex >= items.size()) {
        return false;
    }

    ItemType item = items[itemIndex];
    if (!applyItemEffect(player_, dealer_, item)) {
        return false;
    }

    ItemType removed = ItemType::Magnifier;
    player_.removeItemAt(itemIndex, removed);
    return true;
}

void GameEngine::resolveShot(Combatant& shooter, Combatant& target, TargetSide aim) {
    if (chamber_.isEmpty()) {
        reloadChamberForRound();
    }

    ShellType fired = ShellType::Blank;
    chamber_.fireFront(fired);

    bool isSelf = (aim == TargetSide::Self);
    bool isLive = (fired == ShellType::Live);
    Combatant& victim = isSelf ? shooter : target;
    bool aimedAtPlayer = (&victim == &player_);
    std::string aimText = isSelf ? "自己" : target.getName();

    statsManager_.recordShot(isLive, isSelf);

    lastShot_.active = true;
    lastShot_.isLive = isLive;
    lastShot_.aimedAtPlayer = aimedAtPlayer;

    if (isLive) {
        int damage = shooter.hasSawBoost() ? 2 : 1;
        shooter.setSawBoost(false);
        victim.takeDamage(damage);
        lastShot_.damageDealt = damage;
        lastShot_.headline = shooter.getName() + " 向 " + aimText + " 开出【实弹】(-" + std::to_string(damage) + " HP)";
        appendLog("【实弹！】" + shooter.getName() + " 向 " + aimText +
                  " 开枪，造成 " + std::to_string(damage) + " 点伤害！（" +
                  victim.getName() + " 剩余生命 " + std::to_string(victim.getHp()) + "）");
        checkRoundEndAndAdvanceTurn(false);
    } else {
        shooter.setSawBoost(false);
        bool extraTurn = isSelf;
        lastShot_.damageDealt = 0;
        lastShot_.headline = shooter.getName() + " 向 " + aimText + " 开出【空包弹】" + (extraTurn ? "（连动）" : "");
        appendLog("【空包弹】" + shooter.getName() + " 向 " + aimText + " 开枪，未造成伤害。" +
                  (extraTurn ? "（向自己开空包弹，获得额外行动机会）" : ""));
        checkRoundEndAndAdvanceTurn(extraTurn);
    }
}

bool GameEngine::playerShoot(TargetSide target) {
    if (phase_ != TurnPhase::PlayerTurn) {
        return false;
    }
    resolveShot(player_, dealer_, target);
    return true;
}

bool GameEngine::executeDealerStep() {
    if (phase_ != TurnPhase::DealerTurn) {
        return false;
    }

    if (dealer_.isHandcuffed()) {
        dealer_.setHandcuffed(false);
        appendLog("【手铐生效】" + dealer_.getName() + " 被拷住，本回合行动跳过！");
        phase_ = TurnPhase::PlayerTurn;
        return true;
    }

    size_t itemIdx = 0;
    if (dealer_.chooseItemToUse(chamber_, itemIdx)) {
        ItemType item = ItemType::Magnifier;
        if (dealer_.removeItemAt(itemIdx, item)) {
            applyItemEffect(dealer_, player_, item);
            if (phase_ == TurnPhase::RoundOver) {
                return true;
            }
        }
    }

    TargetSide aim = dealer_.chooseTarget(chamber_);
    resolveShot(dealer_, player_, aim);
    return true;
}

void GameEngine::checkRoundEndAndAdvanceTurn(bool grantExtraTurnToShooter) {
    if (!player_.isAlive() || !dealer_.isAlive()) {
        phase_ = TurnPhase::RoundOver;
        if (!matchCounted_) {
            matchCounted_ = true;
            bool playerWon = player_.isAlive();
            int completedRounds = std::max(1, roundNumber_ - 1);
            statsManager_.recordMatchResult(playerWon, difficulty_, completedRounds, player_.getHp(), dealer_.getHp());
            if (playerWon) {
                appendLog("=== 本局结束：玩家获胜！ ===");
            } else {
                appendLog("=== 本局结束：庄家获胜！ ===");
            }
        }
        return;
    }

    if (chamber_.isEmpty()) {
        reloadChamberForRound();
    }

    if (phase_ == TurnPhase::PlayerTurn) {
        if (grantExtraTurnToShooter) {
            phase_ = TurnPhase::PlayerTurn;
        } else if (dealer_.isHandcuffed()) {
            dealer_.setHandcuffed(false);
            appendLog("【手铐生效】" + dealer_.getName() + " 跳过本回合，玩家继续行动！");
            phase_ = TurnPhase::PlayerTurn;
        } else {
            phase_ = TurnPhase::DealerTurn;
        }
    } else if (phase_ == TurnPhase::DealerTurn) {
        if (grantExtraTurnToShooter) {
            phase_ = TurnPhase::DealerTurn;
        } else if (player_.isHandcuffed()) {
            player_.setHandcuffed(false);
            appendLog("【手铐生效】玩家被拷住，跳过下一次行动！");
            phase_ = TurnPhase::DealerTurn;
        } else {
            phase_ = TurnPhase::PlayerTurn;
        }
    }
}

void GameEngine::appendLog(const std::string& line) {
    logs_.push_back(line);
    if (logs_.size() > 200) {
        logs_.erase(logs_.begin());
    }
}

void GameEngine::resetStats() {
    statsManager_.resetStats();
    appendLog("[系统] 历史战绩统计已清空。");
}

bool GameEngine::exportStatsReport(const std::string& filePath) const {
    return statsManager_.exportReport(filePath);
}

const StatsManager& GameEngine::getStatsManager() const noexcept {
    return statsManager_;
}

const MatchStats& GameEngine::getStats() const noexcept {
    return statsManager_.getStats();
}

TurnPhase GameEngine::getPhase() const noexcept {
    return phase_;
}

int GameEngine::getRoundNumber() const noexcept {
    return roundNumber_;
}

int GameEngine::getDifficulty() const noexcept {
    return difficulty_;
}

const Player& GameEngine::getPlayer() const noexcept {
    return player_;
}

const Dealer& GameEngine::getDealer() const noexcept {
    return dealer_;
}

const Chamber& GameEngine::getChamber() const noexcept {
    return chamber_;
}

const std::vector<std::string>& GameEngine::getLogs() const noexcept {
    return logs_;
}

const LastShotFeedback& GameEngine::getLastShotFeedback() const noexcept {
    return lastShot_;
}

std::string GameEngine::getWinnerText() const {
    if (phase_ != TurnPhase::RoundOver) {
        return "";
    }
    return player_.isAlive() ? "玩家获胜！点击“新对局”继续挑战。" : "庄家获胜！点击“新对局”卷土重来。";
}

std::string GameEngine::getItemDescription(ItemType type) const {
    std::unique_ptr<Item> itemObj = createItem(type);
    return itemObj->getDescription();
}
