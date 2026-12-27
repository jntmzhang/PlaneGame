#pragma once
#include "aircraft.h"
#include "achievements.h"
#include "equipment.h"
#include <windows.h>
#include <array>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

struct Difficulty {
    const wchar_t* name;
    int speed, hp, coins; // 百分比
    bool inferno=false;
};
inline constexpr Difficulty modes[]={
    {L"简单",80,80,75},{L"普通",100,100,100},
    {L"困难",115,125,150},{L"地狱",135,155,200},
    {L"炼狱",150,200,250,true}
};
inline constexpr int MODE_COUNT=sizeof(modes)/sizeof(modes[0]);

struct UpgradeSpec {
    const wchar_t* title;
    const wchar_t* text;
    int maximum, price;
};
inline constexpr UpgradeSpec upgradesForSale[]={
    {L"强化弹头",L"每级初始伤害 +1",2,300},
    {L"快速装填",L"每级初始攻速 +1",2,200},
    {L"备用机体",L"初始生命 +1，可叠加科技",1,450}
};
inline constexpr int unlockPrice[MODEL_COUNT]={0,150,200,300,350,400};
constexpr int MAX_RANK=5;

namespace escort {
enum Type { Gun, Guard, Medic, Rocket, Count };
constexpr int MaxLevel=5;
constexpr int price[]={160,200,260,320};
constexpr const wchar_t* names[]={L"赤隼",L"蓝盾",L"青苗",L"紫电"};
constexpr const wchar_t* jobs[]={L"攻击",L"防御",L"治疗",L"导弹"};
inline int interval(int id,int level){
    constexpr int base[]={620,2400,32000,2200},step[]={70,350,4000,250};
    return base[id]-(level-1)*step[id];
}
struct Loadout {
    std::array<int,Count> levels{};
    std::array<int,2> slots{-1,-1};
    int slotOf(int id) const {return slots[0]==id?0:slots[1]==id?1:-1;}
    int cost(int id) const {
        int lv=levels.at(id);
        return lv==MaxLevel ? 0 : price[id]+lv*100;
    }
    bool valid() const {
        for(int lv:levels)if(lv<0 || lv>MaxLevel)return false;
        for(int id:slots)if(id<-1 || id>=Count || (id>=0 && !levels[id]))return false;
        return slots[0]<0 || slots[0]!=slots[1];
    }
};
}

// 商店商品编号 0～5 对应战机，之后为所有机型通用的永久强化。
inline constexpr int STAGE_COUNT=8;
struct ProfileData {
    std::array<int,STAGE_COUNT> stars{};
    tech::Levels research{};
    escort::Loadout fleet;
    medals::Book book;
    gear::Inventory inventory;
    int gold=200, mode=1, last=0;
    std::array<int,MODEL_COUNT> rank{1}; // 0 未解锁，1～5 已拥有
    std::array<int,3> boost{};
    int cost(int id) const {
        if(id<MODEL_COUNT){
            int lv=rank.at(id);
            if(!lv) return unlockPrice[id];
            return lv<MAX_RANK ? 100*lv : 0;
        }
        int i=id-MODEL_COUNT,lv=boost.at(i);
        return lv<upgradesForSale[i].maximum ? (lv+1)*upgradesForSale[i].price : 0;
    }
    bool valid() const {
        if(!inventory.valid() || !book.valid() || !fleet.valid() || gold<0 || mode<0 || mode>=MODE_COUNT || last<0 || last>=MODEL_COUNT || !rank[0] || !rank[last]) return false;
        for(int i=0;i<STAGE_COUNT;i++) if(stars[i]<0 || stars[i]>3 || (i && stars[i] && !stars[i-1]))return false;
        for(int lv:research) if(lv<0 || lv>10) return false;
        for(int lv:rank) if(lv<0 || lv>MAX_RANK) return false;
        for(size_t i=0;i<boost.size();++i)
            if(boost[i]<0 || boost[i]>upgradesForSale[i].maximum) return false;
        return true;
    }
};
