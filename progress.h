#pragma once
#include "observers.h"
#include <optional>

enum class Purchase { Success, LockedSave, Maxed, Poor, Locked };
class Progress {
    std::wstring path;
    bool corrupt=false,failed=false;
    ProfileData data;
    EventBus events;
    std::mt19937 lootRng;
    int latest=0;
public:
    Progress(){medals::subscribe(events);}
    void seedLoot(unsigned seed){lootRng.seed(seed);}
    int lastLoot() const {return latest;}
    const ProfileData& get() const { return data; }
    bool error() const { return corrupt || failed; }
    bool damaged() const { return corrupt; }
    void load(const std::wstring& file){
        path=file;
        data={}; latest=0; corrupt=failed=false;
        FILE* f=_wfopen(path.c_str(),L"rb");
        if(!f){ corrupt=GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES; return; }
        std::string raw;
        char buf[4096];
        while(raw.size()<=256*1024){
            size_t n=fread(buf,1,sizeof(buf),f);
            raw.append(buf,n);
            if(n<sizeof(buf))break;
        }
        bool bad=ferror(f) || raw.size()>256*1024;
        fclose(f);
        std::istringstream in(raw);
        std::string magic,extra;
        ProfileData next;
        in>>magic>>next.gold>>next.mode>>next.last;
        for(int& x:next.rank) in>>x;
        for(int& x:next.boost) in>>x;
        bool hasGear=magic=="PlaneGame7";
        bool current=hasGear || magic=="PlaneGame6";
        if(current || magic=="PlaneGame5") for(int& x:next.stars) in>>x;
        else if(magic=="PlaneGame4" || magic=="PlaneGame3" || magic=="PlaneGame2")
            for(int i=0;i<5;++i) in>>next.stars[i]; // 旧档恰有五关，后面紧跟科技等级
        else if(magic!="PlaneGame1")bad=true;
        if(current || magic=="PlaneGame5" || magic=="PlaneGame4" || magic=="PlaneGame3") for(int& x:next.research) in>>x;
        if(current || magic=="PlaneGame5" || magic=="PlaneGame4"){
            for(int& x:next.fleet.levels) in>>x;
            for(int& x:next.fleet.slots) in>>x;
        }
        if(current){
            in>>next.book.kills;
            for(int& x:next.book.status)in>>x;
        }
        if(hasGear && !next.inventory.read(in))bad=true;
        if(bad || !in || !next.valid() || (in>>extra)){
            corrupt=true; return; // 不覆盖有问题的旧档
        }
        data=next;
        events.publish(data,{EventType::Loaded});
    }
    bool save(){
        if(corrupt) return false;
        if(path.empty()) return true; // 独立测试使用内存档
        std::wstring temp=path+L".tmp";
        FILE* f=_wfopen(temp.c_str(),L"wb");
        failed=true;
        if(!f) return false;
        fprintf(f,"PlaneGame7 %d %d %d\n",data.gold,data.mode,data.last);
        for(int x:data.rank) fprintf(f,"%d ",x);
        for(int x:data.boost) fprintf(f,"%d ",x);
        for(int x:data.stars) fprintf(f,"%d ",x);
        for(int x:data.research) fprintf(f,"%d ",x);
        for(int x:data.fleet.levels) fprintf(f,"%d ",x);
        for(int x:data.fleet.slots) fprintf(f,"%d ",x);
        fprintf(f,"\n%d ",data.book.kills);
        for(int x:data.book.status)fprintf(f,"%d ",x);
        data.inventory.write(f);
        bool ok=!ferror(f);
        if(fclose(f)!=0) ok=false;
        if(ok && MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            failed=false;
        else DeleteFileW(temp.c_str());
        return !failed;
    }
    // 不传编号时领取全部。金币与已领标记只写一次，失败一起回滚。
    medals::Receipt claim(std::optional<int> id=std::nullopt){
        auto before=data;
        int amount=0,count=0;
        for(int i=0;i<medals::Count;++i){
            if((id && *id!=i) || data.book.status[i]!=medals::Ready)continue;
            data.book.status[i]=medals::Claimed;
            amount+=medals::catalog[i].coins;
            ++count;
        }
        if(!count)return {medals::Result::Nothing};
        if(data.gold>2000000000-amount){data=before;return {medals::Result::BalanceLimit};}
        data.gold+=amount;
        if(!save()){data=before;return {medals::Result::SaveFailed};}
        return {medals::Result::Paid,amount,count};
    }
    gear::Result changeGear(int id,gear::Action action){
        auto& bag=data.inventory;
        auto it=std::find_if(bag.items.begin(),bag.items.end(),[id](const auto& a){return a.id==id;});
        if(it==bag.items.end())return gear::Result::Missing;
        int& slot=bag.equipped[it->type];
        auto before=data;
        if(action==gear::Action::Equip)slot=slot==id?0:id;
        else if(action==gear::Action::Lock)it->locked=!it->locked;
        else {
            if(it->locked || slot==id)return gear::Result::Protected;
            int coins=gear::prices[it->grade];
            if(data.gold>2000000000-coins)return gear::Result::Full;
            data.gold+=coins;
            bag.items.erase(it);
        }
        if(!save()){data=std::move(before);return gear::Result::Failed;}
        return gear::Result::Ok;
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
            events.publish(data,{EventType::DroneChanged});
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
        events.publish(data,{EventType::ResearchChanged});
        if(!save()){data=before;return Purchase::LockedSave;}
        return Purchase::Success;
    }
    bool choose(int model,int mode){
        if(!data.rank.at(model) || mode<0 || mode>=MODE_COUNT) return false;
        data.last=model; data.mode=mode;
        save();
        return true;
    }
    void recordStars(int i,int value){ data.stars.at(i)=std::max(data.stars.at(i),value); }
    void earn(int coins,std::optional<GameEvent> event={}){
        if(event){
            if(event->type==EventType::BossDown)latest=data.inventory.rollBoss(lootRng);
            events.publish(data,*event);
        }
        data.gold=int(std::min(2000000000LL,static_cast<long long>(data.gold)+coins));
        save();
    }
};

// 对本局累计基础金币统一取整，避免每架护卫的零头都丢失。
struct Earnings {
    int base=0, total=0, bonus=0;
    void add(Progress& wallet,int amount,std::optional<GameEvent> event={}){
        base+=amount;
        int next=int(1LL*base*modes[wallet.get().mode].coins/100);
        wallet.earn(next-total,event);
        total=next;
    }
};
