#pragma once
#include <array>
#include <vector>

struct ProfileData;
enum class EventType { Loaded, EnemyDown, BossDown, StageCleared, ResearchChanged, DroneChanged, Count };
struct GameEvent {
    EventType type;
    int stage=0;   // 关卡编号从 1 开始
    int losses=0;
};

// 固定生命周期的无捕获观察者。同步派发，观察者更新的数据随本次操作一起存档。
class EventBus {
    using Observer=void (*)(ProfileData&,const GameEvent&);
    std::array<std::vector<Observer>,int(EventType::Count)> observers;
public:
    void subscribe(EventType type,Observer fn){
        observers.at(int(type)).push_back(fn);
    }
    void publish(ProfileData& profile,const GameEvent& event) const {
        for(auto fn:observers.at(int(event.type)))fn(profile,event);
    }
};
