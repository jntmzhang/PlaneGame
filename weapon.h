#pragma once
#include "bullet.h"
#include <cstdlib>
#include <array>

// 一次开火所需的只读输入。武器无需持有 Player 指针。
struct FireContext {
    int x, y, shots, power, rate, critChance;
    bool pierce, wings;
    int railMultiplier=5, rayBonus=0, speedBonus=0;
    int extraPierce=0,bossBonus=0;
    std::array<int,5> gearSpeed{};
    int muzzle(int i) const {
        int span=(shots-1)*16;
        return std::clamp(x-span/2,3,WIDTH-span-3)+i*16;
    }
    void emit(std::vector<Bullet>& out,int px,Shot type,int multiplier,
              double vx=0,double vy=-10,int offset=25) const {
        bool crit=critChance>0 && rand()%100<critChance;
        out.emplace_back(px,y-offset,(power*multiplier+(type==Shot::Ray ? rayBonus : 0))*(crit?2:1),pierce,crit,type,vx,vy,extraPierce,bossBonus);
    }
};

class Weapon {
    int remaining=0, interval=1;
protected:
    // 由具体策略生成一轮弹药，返回到下一轮的间隔（战斗帧）。
    virtual int shoot(const FireContext& c,std::vector<Bullet>& out) const = 0;
public:
    const wchar_t* const name;
    const COLORREF color;
    Weapon(const wchar_t* name,COLORREF color) : name(name),color(color) {}
    virtual ~Weapon()=default;
    virtual void draw(HDC,const FireContext&) const {}
    // 用百分之一帧计时，保留不足一帧的余量，低等级科技也能提高平均射速。
    void tick(int bonus) { if (remaining>0) remaining-=100+bonus; }
    void reset() { remaining=0; }
    int progress(int width) const { return width*(interval-std::max(0,remaining))/interval; }
    void fire(const FireContext& c,std::vector<Bullet>& out) {
        if (remaining>0) return;
        interval=100*shoot(c,out);
        remaining+=interval;
        if (c.wings)
            for (int side : {-1,1})
                c.emit(out,std::clamp(c.x+side*53,12,WIDTH-12),Shot::Round,1,0,-10,6);
    }
};

class MachineGun final : public Weapon {
public:
    MachineGun():Weapon(L"机枪",RGB(255,213,89)) {}
    int shoot(const FireContext& c,std::vector<Bullet>& out) const override {
        for(int i=0;i<c.shots;i++) c.emit(out,c.muzzle(i),Shot::Round,1);
        return 14-(c.rate-1)*2;
    }
};

class Shotgun final : public Weapon {
public:
    Shotgun():Weapon(L"霰弹枪",RGB(255,145,81)) {}
    int shoot(const FireContext& c,std::vector<Bullet>& out) const override {
        int count=4+c.shots;
        for(int i=0;i<count;i++) {
            double dx=(2.0*i/(count-1)-1)*5;
            c.emit(out,c.x,Shot::Pellet,1,dx,-9);
        }
        return 32-(c.rate-1)*4;
    }
};

class MissileLauncher final : public Weapon {
public:
    MissileLauncher():Weapon(L"追踪导弹",RGB(103,242,149)) {}
    int shoot(const FireContext& c,std::vector<Bullet>& out) const override {
        for(int i=0;i<c.shots;i++) c.emit(out,c.muzzle(i),Shot::Missile,2,0,-9);
        return 36-(c.rate-1)*4;
    }
};

class BeamGun final : public Weapon {
public:
    BeamGun():Weapon(L"持续激光",RGB(85,229,255)) {}
    int shoot(const FireContext& c,std::vector<Bullet>& out) const override {
        for(int i=0;i<c.shots;i++) c.emit(out,c.muzzle(i),Shot::Ray,1);
        return 13-(c.rate-1)*2;
    }
    void draw(HDC dc,const FireContext& c) const override {
        for(int i=0;i<c.shots;i++) {
            int x=c.muzzle(i),h=c.y-55;
            if(h<=0) continue;
            if(art::beams.draw(dc,x-9,30,19,h)) continue;
            box(dc,x-4,30,9,h,RGB(15,96,143));
            box(dc,x-2,30,5,h,color);
            box(dc,x,30,1,h,RGB(250,255,255));
        }
    }
};

class Railgun final : public Weapon {
public:
    Railgun():Weapon(L"电磁炮",RGB(205,148,255)) {}
    int shoot(const FireContext& c,std::vector<Bullet>& out) const override {
        for(int i=0;i<c.shots;i++) c.emit(out,c.muzzle(i),Shot::Rail,c.railMultiplier,0,-24);
        return 64-(c.rate-1)*8;
    }
};

// 五个策略对象始终存在，切换只改变索引，不会重置装填。
class Arsenal {
    MachineGun machine;
    Shotgun shotgun;
    MissileLauncher missiles;
    BeamGun beam;
    Railgun rail;
    int index=0;
    std::array<Weapon*,5> weapons() { return {&machine,&shotgun,&missiles,&beam,&rail}; }
public:
    std::array<const Weapon*,5> list() const { return {&machine,&shotgun,&missiles,&beam,&rail}; }
    int selected() const { return index; }
    bool select(int code) {
        if(code>=VK_NUMPAD1 && code<=VK_NUMPAD5) code='1'+code-VK_NUMPAD1;
        if(code>='1' && code<='5') index=code-'1';
        else if(code==VK_TAB) index=(index+1)%5;
        else return false;
        return true;
    }
    void reset() {
        index=0;
        for(auto* w:weapons()) w->reset();
    }
    void fire(const FireContext& c,std::vector<Bullet>& out) {
        auto all=weapons();
        for(int i=0;i<5;++i)all[i]->tick(c.speedBonus+c.gearSpeed[i]);
        Weapon* current=weapons()[index];
        current->fire(c,out);
    }
};
