#pragma once
#include <memory>
#include <stdexcept>

enum class Model { Sky, Phantom, Titan, Thor, Hummingbird, Aurora, Count };
constexpr int MODEL_COUNT=int(Model::Count);

// 每次出击从相同的基础参数开始，防止重开时叠加被动。
struct Tuning {
    int defense=3, cooldownPercent=100, dashDiscount=0, shieldExtra=0;
    int railMultiplier=5, rayBonus=0, laserBonus=0;
    bool wings=false;
};

class Aircraft {
public:
    const Model model;
    const wchar_t *const name, *const role, *const ability, *const description;
    const int lives, speed, weaponKey;
    Aircraft(Model model,const wchar_t* name,const wchar_t* role,int lives,int speed,int weaponKey,
             const wchar_t* ability,const wchar_t* description)
        :model(model),name(name),role(role),ability(ability),description(description),
         lives(lives),speed(speed),weaponKey(weaponKey) {}
    virtual ~Aircraft()=default;
    virtual void apply(Tuning& stats) const=0;
    Tuning tuning() const {
        Tuning stats;
        apply(stats);
        return stats;
    }
};

class Sky final : public Aircraft {
public:
    Sky():Aircraft(Model::Sky,L"苍穹号",L"均衡型",3,6,'1',L"纵深防御",L"防线上限 +1，每漏 4 架扣 1 命") {}
    void apply(Tuning& t) const override { ++t.defense; }
};
class Phantom final : public Aircraft {
public:
    Phantom():Aircraft(Model::Phantom,L"幻影号",L"敏捷型",3,8,'2',L"高速回旋",L"闪避冷却从 3 秒缩短至 2 秒") {}
    void apply(Tuning& t) const override { t.dashDiscount=1000; }
};
class Titan final : public Aircraft {
public:
    Titan():Aircraft(Model::Titan,L"泰坦号",L"重装型",4,5,'1',L"重型装甲",L"E 护盾持续时间从 5 秒延长至 7 秒") {}
    void apply(Tuning& t) const override { t.shieldExtra=2000; }
};
class Thor final : public Aircraft {
public:
    Thor():Aircraft(Model::Thor,L"雷神号",L"火力型",3,6,'5',L"超载线圈",L"电磁炮伤害从基础值的 5 倍升至 8 倍") {}
    void apply(Tuning& t) const override { t.railMultiplier=8; }
};
class Hummingbird final : public Aircraft {
public:
    Hummingbird():Aircraft(Model::Hummingbird,L"蜂鸟号",L"召唤型",2,7,'3',L"双翼编队",L"双翼每轮各追加一发，出动无人机时改为挂炮") {}
    void apply(Tuning& t) const override { t.wings=true; }
};
class Aurora final : public Aircraft {
public:
    Aurora():Aircraft(Model::Aurora,L"极光号",L"能量型",2,6,'4',L"光能回路",L"4 号激光每束 +1，空格每段 +2，冷却 −20%") {}
    void apply(Tuning& t) const override {
        t.rayBonus=1; t.laserBonus=2; t.cooldownPercent=80;
    }
};

// 简单工厂负责创建，调用方只依赖 Aircraft 接口。
inline std::unique_ptr<Aircraft> makeAircraft(Model model) {
    switch(model){
        case Model::Sky: return std::make_unique<Sky>();
        case Model::Phantom: return std::make_unique<Phantom>();
        case Model::Titan: return std::make_unique<Titan>();
        case Model::Thor: return std::make_unique<Thor>();
        case Model::Hummingbird: return std::make_unique<Hummingbird>();
        case Model::Aurora: return std::make_unique<Aurora>();
        default: throw std::invalid_argument("Unknown aircraft");
    }
}
