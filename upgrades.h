#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

// 枚举值从 0 连续编号，Count 只用于计算种类总数。
enum class Perk { Pierce, Critical, Wing, Drain, Barrier, Magnet, Power, Beam, Bounty, Count };
constexpr int PERK_COUNT = static_cast<int>(Perk::Count);

struct PerkInfo {
    const wchar_t* name;
    const wchar_t* line1;
    const wchar_t* line2;
    int maxLevel;  // 0 表示可持续叠加
};
inline constexpr PerkInfo catalog[PERK_COUNT] = {
    {L"穿透弹", L"子弹穿过首个目标", L"可再命中一架敌机", 1},
    {L"暴击核心", L"子弹暴击率 +20%", L"暴击造成双倍伤害", 3},
    {L"双翼编队", L"两侧各增加一架僚机", L"每轮各发射一颗子弹", 1},
    {L"击破回血", L"每击落 20 架敌机", L"回复 1 条命，上限 5", 1},
    {L"应急护盾", L"自动抵挡一次伤害", L"消耗后 30 秒充能", 1},
    {L"磁力牵引", L"自动吸引附近道具", L"牵引半径 180 像素", 1},
    {L"重型弹头", L"每颗子弹伤害 +1", L"可突破基础伤害上限", 0},
    {L"激光增幅", L"每次激光伤害 +2", L"完整命中多造成 40 点", 0},
    {L"赏金猎人", L"击落非 Boss 敌机", L"每架额外获得 50 分", 0}
};
inline const PerkInfo& info(Perk p) { return catalog[static_cast<int>(p)]; }

class Upgrades {
    std::array<int,PERK_COUNT> levels{};
    int barrierMs = 0, drainKills = 0;
public:
    int level(Perk p) const { return levels[static_cast<int>(p)]; }
    bool available(Perk p) const {
        int cap = info(p).maxLevel;
        return cap == 0 || level(p) < cap;
    }
    bool learn(Perk p) {
        if (!available(p)) return false;
        levels[static_cast<int>(p)]++;
        return true;
    }
    void update(int ms) { barrierMs = std::max(0,barrierMs-ms); }
    bool barrierReady() const { return level(Perk::Barrier) && barrierMs == 0; }
    int rechargeSeconds() const { return (barrierMs+999)/1000; }
    bool blockHit() {
        if (!barrierReady()) return false;
        barrierMs = 30000;
        return true;
    }
    bool healOnKill() {
        if (!level(Perk::Drain)) return false;
        if (++drainKills < 20) return false;
        drainKills = 0;
        return true;
    }
    int killsToHeal() const { return 20-drainKills; }
};

using Offers = std::array<Perk,3>;

// 产生一轮候选，不改变玩家已经选择的强化。
inline Offers drawOffers(const Upgrades& owned, std::mt19937& rng) {
    std::vector<Perk> pool;
    for (int i=0; i<PERK_COUNT; i++) {
        Perk p = static_cast<Perk>(i);
        if (owned.available(p)) pool.push_back(p);
    }
    // Power、Beam、Bounty 始终留在池中。
    std::shuffle(pool.begin(),pool.end(),rng);
    return {pool.at(0),pool.at(1),pool.at(2)};
}
