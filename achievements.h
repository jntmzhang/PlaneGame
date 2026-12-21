#pragma once
#include "events.h"
#include "tech.h"
#include <numeric>

namespace medals {
// 存档按此顺序保存状态。新增成就时应追加并升级存档格式。
enum Id { FirstBoss, Ace, Perfect, Escape, Frost, Storm, Scientist, Engineer, Galaxy, Count };
struct Spec {
    const wchar_t *title,*goal;
    int target,coins;
};
inline constexpr std::array<Spec,Count> catalog{{
    {L"初战告捷",L"首次击败首领",1,100},
    {L"王牌飞行员",L"累计击落 1000 架敌机",1000,500},
    {L"完美通关",L"任意关卡获得三星",3,200},
    {L"黑洞逃生",L"黑洞边界零损命通关",1,400},
    {L"极寒征服者",L"通关极寒冰环",1,300},
    {L"风暴幸存者",L"通关陨石风暴",1,500},
    {L"科技大师",L"全部永久科技满级",tech::Count,1000},
    {L"无人机专家",L"全部无人机满级",4,800},
    {L"银河征服者",L"八关集齐 24 颗星",24,2000}
}};
enum Status { Locked, Ready, Claimed };
struct Book {
    int kills=0;
    std::array<int,Count> status{};
    bool valid() const {
        if(kills<0 || kills>2000000000)return false;
        for(int s:status)if(s<Locked || s>Claimed)return false;
        return true;
    }
    void unlock(Id id){if(status[id]==Locked)status[id]=Ready;}
    int ready() const {return int(std::count(status.begin(),status.end(),Ready));}
    int complete() const {return Count-int(std::count(status.begin(),status.end(),Locked));}
};
enum class Result { Paid, Nothing, SaveFailed, BalanceLimit };
struct Receipt {Result result;int coins=0;int count=0;};
}
