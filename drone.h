#pragma once
#include "player.h"
#include "progress.h"

namespace escort {
inline constexpr COLORREF colors[]={RGB(255,112,92),RGB(78,196,255),RGB(84,244,165),RGB(201,143,255)};

// 每种机体采用不同的机翼和中心标记，编队界面与战斗复用同一套绘制函数。
inline void icon(HDC dc,int id,int x,int y,int scale){
    auto paint=[&](int dx,int dy,int w,int h,COLORREF c){
        box(dc,x+dx*scale,y+dy*scale,w*scale,h*scale,c);
    };
    COLORREF c=colors[id],white=RGB(238,252,255),dark=RGB(17,40,69);
    for(int side:{-1,1}){
        int left=side<0?-11:5;
        paint(left+1,5,4,5,c);
        paint(left,0,6,7,dark);
        paint(left,-2,6,6,c);
        if(id==Guard){
            paint(left,-7,6,5,c);paint(left+2,-6,2,7,white);
        }else if(id==Medic){
            paint(left+1,-4,4,10,c);paint(left+2,-2,2,5,dark);
        }else{
            paint(left+1,id==Gun?-6:-9,4,7,c);
            paint(left+2,id==Gun?-8:-11,2,6,white);
        }
    }
    paint(-6,-5,12,11,c);paint(-4,-8,8,15,c);paint(-4,-5,8,9,dark);
    if(id==Medic){paint(-1,-4,2,7,white);paint(-3,-2,6,3,white);}
    else if(id==Guard){paint(-3,-3,6,4,white);paint(-1,1,2,2,white);}
    else {paint(-2,-6,4,6,white);paint(-1,-10,2,4,c);}
}
struct Frame {
    int ms;
    Player& pilot;
    const Targets& targets;
    std::vector<Bullet>& shots;
    Volley& incoming;
    bool jammed;
};

// 组合模式：单机和整个编队共享同一组操作。
struct Unit {
    virtual ~Unit()=default;
    virtual void update(Frame& f)=0;
    virtual void draw(HDC dc,int px,int py) const=0;
};
constexpr double pi=3.141592653589793;
inline POINT orbit(int px,int py,double angle){
    // 贴边时让轨道中心向场内平移，避免两机在屏幕角落挤成一团。
    int cx=std::clamp(px,82,WIDTH-82),cy=std::clamp(py,90,HEIGHT-132);
    int x=cx+int(std::lround(68*std::cos(angle)));
    int y=cy+int(std::lround(46*std::sin(angle)));
    return {x,y};
}
class Drone : public Unit {
    double angle;
    int wait=0,flash=0;
protected:
    int id,level;
    virtual bool act(Frame& f,int x,int y)=0;
public:
    Drone(int type,int lv,int slot):angle(slot*pi),id(type),level(lv){
        if(id==Medic)wait=interval(id,level);
    }
    void update(Frame& f) override {
        angle=std::fmod(angle+f.ms*2*pi/4800,2*pi);
        wait=std::max(0,wait-f.ms);
        flash=std::max(0,flash-f.ms);
        if(wait)return;
        POINT p=orbit(f.pilot.posX(),f.pilot.posY(),angle);
        if(act(f,p.x,p.y)){wait=interval(id,level);flash=180;}
    }
    void draw(HDC dc,int px,int py) const override {
        POINT p=orbit(px,py,angle);
        if(flash || (id==Guard && !wait)){
            int r=flash?17+(180-flash)/10:16;
            for(int i=0;i<20;i++)
                box(dc,p.x+int(r*std::cos(i*pi/10)),p.y+int(r*std::sin(i*pi/10)),2,2,colors[id]);
        }
        icon(dc,id,p.x,p.y,1);
        box(dc,p.x-11,p.y+12,22,2,RGB(32,48,76));
        box(dc,p.x-11,p.y+12,22-22*wait/interval(id,level),2,colors[id]);
    }
};
class Shooter final:public Drone {
public:
    using Drone::Drone;
    bool act(Frame& f,int x,int y) override {
        if(f.jammed)return false;
        auto t=droneTarget(f.targets,x,y);
        if(!t)return false;
        double dx=t->x-x,dy=t->y-y,speed=12/std::max(12.,std::hypot(dx,dy));
        f.shots.emplace_back(x,y,id==Rocket?3+level:1+level/3,false,false,
            id==Rocket?Shot::Seeker:Shot::Round,dx*speed,dy*speed);
        return true;
    }
};
class Defender final:public Drone {
public:
    using Drone::Drone;
    bool act(Frame& f,int,int) override {
        for(auto& b:f.incoming)
            if(b.intercept(f.pilot.posX(),f.pilot.posY(),82))return true;
        return false;
    }
};
class Healer final:public Drone {
public:
    using Drone::Drone;
    bool act(Frame& f,int,int) override {
        if(!f.pilot.lifeCount() || f.pilot.lifeCount()>=f.pilot.maxLives())return false;
        f.pilot.addLife();
        return true;
    }
};
class Squadron final:public Unit {
    std::array<std::unique_ptr<Unit>,2> members;
public:
    void deploy(const Loadout& config){
        members={};
        for(int slot=0;slot<2;++slot){
            int id=config.slots[slot];
            if(id<0)continue;
            int lv=config.levels.at(id);
            if(id==Medic)members[slot]=std::make_unique<Healer>(id,lv,slot);
            else if(id==Guard)members[slot]=std::make_unique<Defender>(id,lv,slot);
            else members[slot]=std::make_unique<Shooter>(id,lv,slot);
        }
    }
    void update(Frame& f) override {for(auto& m:members)if(m)m->update(f);}
    void draw(HDC dc,int px,int py) const override {for(auto& m:members)if(m)m->draw(dc,px,py);}
    bool active() const {return members[0] || members[1];}
};
}
