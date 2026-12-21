#pragma once
#include <algorithm>
#include <array>
#include <cstdio>
#include <random>
#include <vector>
#include <istream>

namespace gear {
constexpr int Types=5, Grades=6, Capacity=2048, DropPercent=70;
constexpr int weights[Grades]={35,28,20,11,5,1};
constexpr int prices[Grades]={35,60,100,175,300,500};
constexpr const wchar_t* quality[]={L"普通",L"优秀",L"稀有",L"史诗",L"传说",L"神话"};
enum Stat { Power, Speed, Critical, BossBonus, Special, Count };
using Stats=std::array<int,Count>;
using Setup=std::array<Stats,Types>;
constexpr int maxId=2000000000;

struct Piece {
    int id=0,type=0,grade=0;
    bool locked=false;
    Stats rolls{};
    int maximum(int stat) const {
        int limits[]={1+grade/3,5+grade*4,2+grade*2,1+grade,type==3?1+grade:1+grade/4};
        return limits[stat];
    }
    Stats bonuses() const {
        Stats result=rolls;
        result[Power]+=1+grade/2; // 每件装备自带的固定火力，不占词条
        return result;
    }
    bool valid() const {
        if(id<=0 || type<0 || type>=Types || grade<0 || grade>=Grades)return false;
        int n=0;
        for(int i=0;i<Count;++i){
            if(rolls[i]<0 || rolls[i]>maximum(i))return false;
            if(rolls[i])++n;
        }
        return n==grade;
    }
};

inline Piece generate(std::mt19937& rng){
    Piece item;
    item.type=std::uniform_int_distribution<int>(0,Types-1)(rng);
    item.grade=std::discrete_distribution<int>(weights,weights+Grades)(rng);
    std::array<int,Count> order{Power,Speed,Critical,BossBonus,Special};
    std::shuffle(order.begin(),order.end(),rng);
    for(int i=0;i<item.grade;++i){
        int stat=order[i];
        item.rolls[stat]=std::uniform_int_distribution<int>(1,item.maximum(stat))(rng);
    }
    return item;
}

struct Inventory {
    int nextId=1;
    std::array<int,Types> equipped{};
    std::vector<Piece> items;
    const Piece* find(int id) const {
        if(!id)return nullptr;
        auto it=std::lower_bound(items.begin(),items.end(),id,[](const Piece& a,int b){return a.id<b;});
        return it!=items.end() && it->id==id ? &*it : nullptr;
    }
    Setup setup() const {
        Setup out{};
        for(int i=0;i<Types;++i)if(auto p=find(equipped[i]))out[i]=p->bonuses();
        return out;
    }
    bool valid() const {
        if(nextId<1 || nextId>maxId || items.size()>Capacity)return false;
        int prev=0;
        for(auto& item:items){
            if(!item.valid() || item.id<=prev || item.id>=nextId)return false;
            prev=item.id;
        }
        for(int i=0;i<Types;++i)if(equipped[i]){
            auto item=find(equipped[i]);
            if(!item || item->type!=i)return false;
        }
        return true;
    }
    // 0 未掉落，-1 仓库已满，正数为新装备的永久编号
    int rollBoss(std::mt19937& rng){
        if(std::uniform_int_distribution<int>(1,100)(rng)>DropPercent)return 0;
        if(items.size()>=Capacity || nextId>=maxId)return -1;
        Piece item=generate(rng);
        item.id=nextId++;
        items.push_back(item);
        return item.id;
    }
    bool read(std::istream& in){
        int n;
        if(!(in>>nextId>>n) || n<0 || n>Capacity)return false;
        for(int& id:equipped)if(!(in>>id))return false;
        items.resize(n);
        for(auto& a:items){
            if(!(in>>a.id>>a.type>>a.grade>>a.locked))return false;
            for(int& v:a.rolls)if(!(in>>v))return false;
        }
        return valid();
    }
    void write(FILE* f) const {
        fprintf(f,"\n%d %d",nextId,int(items.size()));
        for(int id:equipped)fprintf(f," %d",id);
        for(auto& a:items){
            fprintf(f,"\n%d %d %d %d",a.id,a.type,a.grade,int(a.locked));
            for(int v:a.rolls)fprintf(f," %d",v);
        }
        fprintf(f,"\n");
    }
};
enum class Action { Equip, Lock, Recycle };
enum class Result { Ok, Missing, Protected, Full, Failed };
}
