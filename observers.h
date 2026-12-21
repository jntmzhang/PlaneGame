#pragma once
#include "profile.h"

namespace medals {
static_assert(escort::Count==catalog[Engineer].target && STAGE_COUNT*3==catalog[Galaxy].target);

inline int progress(const ProfileData& p,int id){
    const int target=catalog.at(id).target;
    if(p.book.status[id]!=Locked)return target; // 已取得的成就不随调参丢失
    switch(id){
        case Ace:return std::min(target,p.book.kills);
        case Perfect:return *std::max_element(p.stars.begin(),p.stars.end());
        case Galaxy:return std::accumulate(p.stars.begin(),p.stars.end(),0);
        case Scientist:{
            int full=0;
            for(int i=0;i<tech::Count;++i)if(p.research[i]>=tech::rules[i].maximum)++full;
            return full;
        }
        case Engineer:return int(std::count(p.fleet.levels.begin(),p.fleet.levels.end(),escort::MaxLevel));
        default:return 0;
    }
}
inline void combat(ProfileData& p,const GameEvent& e){
    if(e.type==EventType::EnemyDown && p.book.kills<2000000000)++p.book.kills;
    if(p.book.kills>=catalog[Ace].target)p.book.unlock(Ace);
    if(e.type==EventType::BossDown || p.stars[0])p.book.unlock(FirstBoss);
}
inline void campaign(ProfileData& p,const GameEvent& e){
    if(progress(p,Perfect)==3)p.book.unlock(Perfect);
    // 旧档的两星无法区分零漏敌和零损命，只有三星能直接补认。
    if(p.stars[5]==3 || (e.type==EventType::StageCleared && e.stage==6 && e.losses==0))
        p.book.unlock(Escape);
    if(p.stars[6])p.book.unlock(Frost);
    if(p.stars[7])p.book.unlock(Storm);
    if(progress(p,Galaxy)==catalog[Galaxy].target)p.book.unlock(Galaxy);
}
inline void workshop(ProfileData& p,const GameEvent&){
    for(Id id:{Scientist,Engineer})if(progress(p,id)==catalog[id].target)p.book.unlock(id);
}
inline void subscribe(EventBus& events){
    for(auto t:{EventType::Loaded,EventType::EnemyDown,EventType::BossDown,EventType::StageCleared})
        events.subscribe(t,combat);
    for(auto t:{EventType::Loaded,EventType::StageCleared})events.subscribe(t,campaign);
    for(auto t:{EventType::Loaded,EventType::ResearchChanged,EventType::DroneChanged})
        events.subscribe(t,workshop);
}
}
