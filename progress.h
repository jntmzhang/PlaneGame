#pragma once
#include "aircraft.h"
#include "tech.h"
#include <windows.h>
#include <array>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

struct Difficulty {
    const wchar_t* name;
    int speed, hp, coins; // 百分比
};
inline constexpr Difficulty modes[]={
    {L"简单",80,80,75},{L"普通",100,100,100},
    {L"困难",115,125,150},{L"地狱",135,155,200}
};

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
        if(!fleet.valid() || gold<0 || mode<0 || mode>=4 || last<0 || last>=MODEL_COUNT || !rank[0] || !rank[last]) return false;
        for(int i=0;i<STAGE_COUNT;i++) if(stars[i]<0 || stars[i]>3 || (i && stars[i] && !stars[i-1]))return false;
        for(int lv:research) if(lv<0 || lv>10) return false;
        for(int lv:rank) if(lv<0 || lv>MAX_RANK) return false;
        for(size_t i=0;i<boost.size();++i)
            if(boost[i]<0 || boost[i]>upgradesForSale[i].maximum) return false;
        return true;
    }
};

enum class Purchase { Success, LockedSave, Maxed, Poor, Locked };
class Progress {
    std::wstring path;
    bool corrupt=false,failed=false;
    ProfileData data;
public:
    const ProfileData& get() const { return data; }
    bool error() const { return corrupt || failed; }
    bool damaged() const { return corrupt; }
    void load(const std::wstring& file){
        path=file;
        data={}; corrupt=failed=false;
        FILE* f=_wfopen(path.c_str(),L"rb");
        if(!f){ corrupt=GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES; return; }
        char buf[512];
        size_t n=fread(buf,1,sizeof(buf),f);
        bool bad=ferror(f) || n==sizeof(buf);
        fclose(f);
        std::istringstream in(std::string(buf,n));
        std::string magic,extra;
        ProfileData next;
        in>>magic>>next.gold>>next.mode>>next.last;
        for(int& x:next.rank) in>>x;
        for(int& x:next.boost) in>>x;
        if(magic=="PlaneGame5") for(int& x:next.stars) in>>x;
        else if(magic=="PlaneGame4" || magic=="PlaneGame3" || magic=="PlaneGame2")
            for(int i=0;i<5;++i) in>>next.stars[i]; // 旧档恰有五关，后面紧跟科技等级
        else if(magic!="PlaneGame1")bad=true;
        if(magic=="PlaneGame5" || magic=="PlaneGame4" || magic=="PlaneGame3") for(int& x:next.research) in>>x;
        if(magic=="PlaneGame5" || magic=="PlaneGame4"){
            for(int& x:next.fleet.levels) in>>x;
            for(int& x:next.fleet.slots) in>>x;
        }
        if(bad || !in || !next.valid() || (in>>extra)){
            corrupt=true; return; // 不覆盖有问题的旧档
        }
        data=next;
    }
    bool save(){
        if(corrupt) return false;
        if(path.empty()) return true; // 独立测试使用内存档
        std::wstring temp=path+L".tmp";
        FILE* f=_wfopen(temp.c_str(),L"wb");
        failed=true;
        if(!f) return false;
        fprintf(f,"PlaneGame5 %d %d %d\n",data.gold,data.mode,data.last);
        for(int x:data.rank) fprintf(f,"%d ",x);
        for(int x:data.boost) fprintf(f,"%d ",x);
        for(int x:data.stars) fprintf(f,"%d ",x);
        for(int x:data.research) fprintf(f,"%d ",x);
        for(int x:data.fleet.levels) fprintf(f,"%d ",x);
        for(int x:data.fleet.slots) fprintf(f,"%d ",x);
        bool ok=!ferror(f);
        if(fclose(f)!=0) ok=false;
        if(ok && MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            failed=false;
        else DeleteFileW(temp.c_str());
        return !failed;
    }
    Purchase buy(int id){
        int price=data.cost(id);
        if(!price) return Purchase::Maxed;
        if(data.gold<price) return Purchase::Poor;
        auto before=data;
        data.gold-=price;
        if(id<MODEL_COUNT) ++data.rank[id];
        else ++data.boost[id-MODEL_COUNT];
        if(!save()){ data=before; return Purchase::LockedSave; }
        return Purchase::Success;
    }
    Purchase changeDrone(int id,bool buy){
        if(id<0 || id>=escort::Count)return Purchase::Locked;
        auto before=data;
        auto& fleet=data.fleet;
        int empty=fleet.slotOf(-1);
        if(buy){
            int price=fleet.cost(id);
            if(!price)return Purchase::Maxed;
            if(data.gold<price)return Purchase::Poor;
            data.gold-=price;
            if(++fleet.levels[id]==1 && empty>=0)fleet.slots[empty]=id;
        }else{
            if(!fleet.levels[id])return Purchase::Locked;
            int current=fleet.slotOf(id);
            if(current>=0)fleet.slots[current]=-1;
            else if(empty>=0)fleet.slots[empty]=id;
            else return Purchase::Locked;
        }
        if(!save()){data=before;return Purchase::LockedSave;}
        return Purchase::Success;
    }
    Purchase research(int id){
        const auto& r=tech::rules.at(id);
        int price=r.price(data.research[id]);
        if(!price)return Purchase::Maxed;
        if(!r.unlocked(data.research))return Purchase::Locked;
        if(data.gold<price)return Purchase::Poor;
        auto before=data;
        data.gold-=price;
        ++data.research[id];
        if(!save()){data=before;return Purchase::LockedSave;}
        return Purchase::Success;
    }
    bool choose(int model,int mode){
        if(!data.rank.at(model) || mode<0 || mode>=4) return false;
        data.last=model; data.mode=mode;
        save();
        return true;
    }
    void recordStars(int i,int value){ data.stars.at(i)=std::max(data.stars.at(i),value); }
    void earn(int coins){
        data.gold=int(std::min(2000000000LL,static_cast<long long>(data.gold)+coins));
        save();
    }
};

// 对本局累计基础金币统一取整，避免每架护卫的零头都丢失。
struct Earnings {
    int base=0, total=0, bonus=0;
    void add(Progress& wallet,int amount){
        base+=amount;
        int next=int(1LL*base*modes[wallet.get().mode].coins/100);
        wallet.earn(next-total);
        total=next;
    }
};
