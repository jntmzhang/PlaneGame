#pragma once
#include "progress.h"
#include "enemy.h"
#include <memory>
#include "physics.h"

// 每关单独拥有的运行状态。地图动画与掉落随机数相互独立。
struct SectorState {
    int ms=0;
    physics::Vec velocity{};
    int thaw=0;
    int wave=-1, impacts=0;
    struct Rock { double x,y; };
    std::vector<Rock> rocks;
};
class Stage {
public:
    const wchar_t *name,*story,*hint;
    const int goal,rank,prize,formation;
    Stage(const wchar_t* n,const wchar_t* s,const wchar_t* h,int g,int r,int p,int f)
        :name(n),story(s),hint(h),goal(g),rank(r),prize(p),formation(f){}
    virtual ~Stage()=default;
    virtual Kind spawn(int serial) const=0;
    virtual physics::Motion motion(SectorState&,int,physics::Vec) const {return {};}
    virtual bool update(SectorState&,int,int,int) const {return false;}
    virtual bool jammed(int) const {return false;}
    virtual void draw(HDC,const SectorState&) const {}
};
class OrbitStage final: public Stage {
public:
    OrbitStage():Stage(L"近地轨道",L"地面站收到求救信号，击穿封锁线，打开救援航道。",L"双机巡逻 · 留意快速侦察机",12,1,50,2){}
    Kind spawn(int n) const override {return n%4 ? Kind::Fighter : Kind::Scout;}
};
class BeltStage final: public Stage {
public:
    BeltStage():Stage(L"陨石带",L"救援信号来自碎石群深处，护送运输队穿过陨石带。",L"躲避橙色陨石 · 陨石不消耗防线",16,2,70,3){}
    Kind spawn(int n) const override {return n%5==0 ? Kind::Transport : n%3 ? Kind::Fighter : Kind::Tracker;}
    bool update(SectorState& s,int dt,int x,int y) const override {
        if(s.ms/2100!=(s.ms-dt)/2100) s.rocks.push_back({double(40+((s.ms/2100)*271)%(WIDTH-80)),12});
        bool hit=false;
        for(auto& r:s.rocks){
            r.y+=dt*.19;
            if(std::hypot(r.x-x,r.y-y)<32){hit=true;r.y=HEIGHT+30;}
        }
        s.rocks.erase(std::remove_if(s.rocks.begin(),s.rocks.end(),[](auto r){return r.y>HEIGHT+20;}),s.rocks.end());
        return hit;
    }
    void draw(HDC dc,const SectorState& s) const override {
        for(auto r:s.rocks){
            int x=int(r.x),y=int(r.y);
            for(int i=0;i<8;i++)box(dc,x-5+i/2,y-15-i*4,10-i,4,RGB(246-i*23,119-i*11,36));
            for(int j=-16;j<=16;j++){
                int w=int(sqrt(270-j*j));
                box(dc,x-w,y+j,2*w,1,RGB(255,173,67));
                if(w>4)box(dc,x-w+3,y+j,2*w-6,1,RGB(134-j*3,67-j,46));
            }
            box(dc,x-6,y-8,7,6,RGB(95,43,36));box(dc,x+3,y+3,6,5,RGB(95,43,36));
        }
    }
};
class StormStage final: public Stage {
public:
    StormStage():Stage(L"电磁星云",L"敌方干扰塔切断了火控链路，利用脉冲间隙突破。",L"每 9 秒停火 1.2 秒 · 主动技能仍可用",20,3,90,3){}
    Kind spawn(int n) const override {return n%5==0?Kind::Sniper:n%2?Kind::Tracker:Kind::Fighter;}
    bool jammed(int t) const override {return t%9000>=7800;}
    void draw(HDC dc,const SectorState& s) const override {
        if(s.ms%9000<6400)return;
        box(dc,6,70,112,25,RGB(50,21,84));SetTextColor(dc,RGB(252,208,255));
        label(dc,14,74,jammed(s.ms)?L"干扰中 · 停火":L"电磁脉冲预警");
        SetTextColor(dc,RGB(225,242,255));
    }
};
class ArmadaStage final: public Stage {
public:
    ArmadaStage():Stage(L"敌方舰队",L"发现敌舰集结，摧毁轰炸编队，夺取要塞坐标。",L"六机编队 · 优先拦截轰炸机",24,4,120,6){}
    Kind spawn(int n) const override {return n%6==0?Kind::Elite:n%3==0?Kind::Bomber:Kind::Fighter;}
};
class CitadelStage final: public Stage {
public:
    CitadelStage():Stage(L"深空要塞",L"摧毁核心母舰，恢复地球与外环殖民地的联系。",L"避开红色预警带 · 要塞首领有三个阶段",30,5,160,5){}
    Kind spawn(int n) const override {return n%5==0?Kind::Elite:n%3==0?Kind::Sniper:Kind::Tracker;}
    int lane(int t) const {return (1+2*((t/5000*3+2)%7))*WIDTH/14;}
    bool update(SectorState& s,int,int x,int) const override {
        return s.ms%5000>=4600 && abs(x-lane(s.ms))<=36;
    }
    void draw(HDC dc,const SectorState& s) const override {
        int t=s.ms%5000,x=lane(s.ms);
        if(t<3200)return;
        if(t>=4600)box(dc,x-23,30,47,HEIGHT-30,RGB(243,61,103));
        for(int i:{-24,24})box(dc,x+i,30,2,HEIGHT-30,RGB(255,105,110));
    }
};

#include "frontier.h"

class StageManager {
    std::array<std::unique_ptr<Stage>,STAGE_COUNT> maps{std::make_unique<OrbitStage>(),
        std::make_unique<BeltStage>(),std::make_unique<StormStage>(),
        std::make_unique<ArmadaStage>(),std::make_unique<CitadelStage>(),
        std::make_unique<GravityStage>(),std::make_unique<FrostStage>(),std::make_unique<MeteorStage>()};
    int index=-1;
    SectorState state;
public:
    int selection=0,stars=0,award=0,losses=0,animation=0;
    bool active() const {return index>=0;}
    int number() const {return index+1;}
    bool finalMap() const {return index==int(maps.size())-1;}
    const Stage& at(int i) const {return *maps.at(i);}
    const Stage& current() const {return at(index);}
    void endless(){index=-1;state={};}
    void reset(){state={};stars=award=losses=animation=0;}
    bool start(int i,const ProfileData& p){
        if(i<0 || i>=int(maps.size()) || (i && !p.stars[i-1])) return false;
        index=selection=i;reset();return true;
    }
    bool next(const ProfileData& p){return active() && stars && start(index+1,p);}
    physics::Motion advance(int ms,int x,int y){
        if(!active())return {};
        state.ms+=ms;
        return current().motion(state,ms,{double(x),double(y)});
    }
    bool collide(int ms,int x,int y){
        return active() && current().update(state,ms,x,y);
    }
    bool jammed() const {return active() && current().jammed(state.ms);}
    void draw(HDC dc) const {if(active())current().draw(dc,state);}
    void resize(int w,int h){for(auto& r:state.rocks){r.x*=double(w)/WIDTH;r.y*=double(h)/HEIGHT;}}
    void clear(Progress& wallet,Earnings& earned,int escapes){
        if(!active() || stars)return;
        stars=1+(escapes==0)+(losses==0);
        int before=earned.total;
        wallet.recordStars(index,stars);
        earned.add(wallet,current().prize+10*(stars-1),GameEvent{EventType::StageCleared,number(),losses});
        award=earned.total-before;
    }
};
