#pragma once
#include "player.h"
#include <memory>
#include <string>

// Stage 决定招式强度，Phase 决定这一帧正在做什么。
class Boss {
public:
    enum class Stage { Normal = 1, Enhanced, Frenzy };
    enum class Phase { Prepare, Rest, Warning, Strike };
    static constexpr int HALF_W = 77, HALF_H = 36;
private:
    int hp, maxHp, dx;
    int timer = 70, transitionMs = 0;
    Stage stage = Stage::Normal;

    Stage stageForHealth() const {
        if (hp*10 <= maxHp*3) return Stage::Frenzy;
        if (hp*10 <= maxHp*6) return Stage::Enhanced;
        return Stage::Normal;
    }
    void nextPhase(int px, int py, Volley& out) {
        int delay = std::max(32,76-4*level-8*(tier()-1));
        switch (phase) {
            case Phase::Prepare:
                volley(out);
                phase = Phase::Rest;
                timer = delay;
                break;
            case Phase::Rest:
                lockTargets(px,py);
                phase = Phase::Warning;
                timer = std::max(38,62-2*level-4*(tier()-1));
                break;
            case Phase::Warning:
                phase = Phase::Strike;
                timer = 20;
                strike(out);
                break;
            case Phase::Strike:
                phase = Phase::Prepare;
                timer = delay;
                break;
        }
    }

protected:
    const int level;
    int x = WIDTH/2, y = 120, flashMs = 0;
    Phase phase = Phase::Prepare;
    std::vector<int> targets;
    int targetY = 0;
    int tier() const { return static_cast<int>(stage); }
    explicit Boss(int rank) : hp(160+(rank-1)*110), maxHp(hp),
        dx(std::min(5,2+rank/2)), level(rank) {}

    virtual void volley(Volley& out) = 0;
    virtual void strike(Volley&) {}
    virtual void paint(HDC dc) const = 0;
    virtual void updateExtras(Volley&) {}
    virtual void resizeExtras(int,int) {}
    virtual void lockTargets(int px,int py) {
        targetY = py;
        targets = {px};
        // 从玩家所在列向可用空间较大的一侧增加预警线。
        int side = px < WIDTH/2 ? 1 : -1;
        for (int i=1; i<tier(); i++) targets.push_back(px+side*i*135);
    }
    virtual bool specialHit(int px,int) const {
        if (phase != Phase::Strike) return false;
        for (int tx : targets) if (abs(px-tx)<=34) return true;
        return false;
    }
    virtual void paintAttack(HDC dc) const {
        if (phase != Phase::Warning && phase != Phase::Strike) return;
        for (int tx : targets) {
            bool fire = phase == Phase::Strike;
            box(dc,tx-16,65,33,HEIGHT-65,fire ? accent() : RGB(74,31,55));
            for (int d : {-16,15}) box(dc,tx+d,65,2,HEIGHT-65,accent());
            if (fire) box(dc,tx-6,65,13,HEIGHT-65,RGB(255,245,213));
        }
    }

public:
    virtual ~Boss() = default;
    virtual std::wstring name() const = 0;
    virtual const wchar_t* hint() const = 0;
    virtual COLORREF accent() const = 0;
    virtual const wchar_t* attackName() const = 0;
    virtual void addTargets(Targets& list) const { list.push_back({x,y,0}); }
    virtual void intercept(std::vector<Bullet>&,const Player&) {}
    int posX() const { return x; }
    int posY() const { return y; }
    int rank() const { return level; }
    int health() const { return hp; }
    void scaleHealth(int percent){ hp=maxHp=maxHp*percent/100; }
    int maximum() const { return maxHp; }
    bool active() const { return hp>0; }
    int points() const { return 1000*level; }
    Stage currentStage() const { return stage; }
    Phase currentPhase() const { return phase; }
    const wchar_t* stageName() const {
        if (stage==Stage::Frenzy) return L"III 狂暴";
        if (stage==Stage::Enhanced) return L"II 强化";
        return L"I 常态";
    }
    void resize(int w,int h) {
        if (!active()) return;
        x = std::clamp(MulDiv(x,w,WIDTH),85,w-85);
        for (int& tx : targets) tx = MulDiv(tx,w,WIDTH);
        targetY = MulDiv(targetY,h,HEIGHT);
        resizeExtras(w,h);
    }
    void update(int ms,int px,int py,Volley& out) {
        if (!active()) return;
        flashMs = std::max(0,flashMs-ms);
        transitionMs = std::max(0,transitionMs-ms);
        if (phase == Phase::Prepare || phase == Phase::Rest) {
            x += dx;
            if (x<=85 || x>=WIDTH-85) {
                x = std::clamp(x,85,WIDTH-85);
                dx = -dx;
            }
        }
        updateExtras(out);
        if (--timer<=0) nextPhase(px,py,out);
    }
    bool threatens(int px,int py) const {
        return active() && (specialHit(px,py) || (abs(px-x)<=92 && abs(py-y)<=52));
    }
    bool takeDamage(int amount,bool effects) {
        if (!active() || amount<=0) return false;
        hp = std::max(0,hp-amount);
        if (effects) flashMs = 65;
        if (hp==0) return true;
        Stage next = stageForHealth();
        if (next!=stage) {
            stage = next;
            // 取消旧预警或持续激光，给玩家重新走位的时间。
            phase = Phase::Prepare;
            targets.clear();
            timer = 45;
            transitionMs = 650;
        }
        return false;
    }
    void draw(HDC dc) const {
        if (!active()) return;
        paintAttack(dc);
        auto& sprite=flashMs && showEffects ? art::hitBoss : art::commanders;
        if(!sprite.draw(dc,x-83,y-41,166,83,(level-1)%3)) paint(dc);
    }
    void drawStatus(HDC dc) const {
        if(!active()) return;
        int left = WIDTH/2-220;
        box(dc,left-8,29,456,37,RGB(8,18,38));
        box(dc,left,52,440,10,RGB(66,36,58));
        box(dc,left,52,440*hp/maxHp,10,accent());
        for (int mark : {30,60}) box(dc,left+440*mark/100,51,2,12,RGB(251,250,229));
        for(int i=1;i<20;i++) box(dc,left+22*i,52,1,10,RGB(12,27,52));
        SetTextColor(dc,RGB(239,247,255));
        SetTextAlign(dc,TA_CENTER);
        std::wstring status = transitionMs ? L"阶段切换" :
            phase==Phase::Warning ? std::wstring(attackName())+L"预警" :
            phase==Phase::Strike ? attackName() : phase==Phase::Prepare ? L"准备" : L"巡航";
        label(dc,WIDTH/2,31,name()+L" Lv."+std::to_wstring(level)+L"     "+stageName()+
              L"     "+std::to_wstring(hp)+L" / "+std::to_wstring(maxHp)+L"     "+status);
        SetTextAlign(dc,TA_LEFT);
    }
};

class FlameBoss final : public Boss {
public:
    explicit FlameBoss(int rank) : Boss(rank) {}
    std::wstring name() const override { return L"赤焰母舰"; }
    COLORREF accent() const override { return RGB(255,80,83); }
    const wchar_t* hint() const override { return L"穿过扇形弹间隙，横移避开红色光束"; }
    const wchar_t* attackName() const override { return L"激光"; }
private:
    void volley(Volley& out) override {
        int spread = std::min(6,3+(level-1)/2+tier()-1);
        for (int i=-spread;i<=spread;i++) out.emplace_back(x+i*10,y+32,i*1.5);
    }
    void strike(Volley& out) override {
        // 狂暴时，激光启动的同时两翼各发射一颗向内交叉的子弹。
        if (tier()==3)
            for (int side : {-1,1}) out.emplace_back(x+side*62,y+28,-side*3,5);
    }
    void paint(HDC dc) const override {
        COLORREF red = RGB(214,53,72), gold = RGB(255,182,62);
        COLORREF steel = RGB(79,98,137), dark = RGB(31,38,65);
        if (showEffects && flashMs > 0) red = steel = gold = RGB(255,255,255);
        box(dc, x-78, y-14, 157, 28, steel);
        for (int side : {-1, 1}) {
            for (int offset : {38, 62}) {
                int p = x + side * offset;
                box(dc, p-5, y-37, 11, 18, gold);
                box(dc, p-10, y-26, 21, 51, red);
                box(dc, p-6, y-19, 13, 36, dark);
                box(dc, p-4, y+17, 9, 14, gold);
            }
        }
        box(dc, x-29, y-22, 59, 47, red);
        box(dc, x-20, y-31, 41, 65, steel);
        box(dc, x-14, y-20, 29, 47, dark);
        box(dc, x-9, y-12, 19, 25, gold);
        box(dc, x-5, y-8, 11, 17, RGB(255,250,214));
        box(dc, x-11, y+27, 23, 13, red);
    }
};

class ThunderBoss final : public Boss {
public:
    explicit ThunderBoss(int rank) : Boss(rank) {}
    std::wstring name() const override { return L"雷霆战舰"; }
    COLORREF accent() const override { return RGB(65,201,255); }
    const wchar_t* hint() const override { return L"引开追踪弹，锁定后离开蓝色雷击圈"; }
    const wchar_t* attackName() const override { return L"雷击"; }
private:
    static constexpr int RADIUS = 68;
    void volley(Volley& out) override {
        for (int i=0;i<=tier()+1;i++) {
            int offset = (2*i-tier()-1)*16;
            out.emplace_back(x+offset,y+26,offset/32.0,4.5);
            out.back().trackFor(28+8*tier());
        }
        if (tier()>=2) out.emplace_back(x,y+32,0,9);
    }
    void strike(Volley& out) override {
        if (tier()==3)
            for (int d : {-4,-2,0,2,4}) out.emplace_back(x,y+32,d,5);
    }
    bool specialHit(int px,int py) const override {
        if (phase!=Phase::Strike) return false;
        for (int tx : targets)
            if (std::hypot(px-tx,py-targetY)<=RADIUS) return true;
        return false;
    }
    void paintAttack(HDC dc) const override {
        if (phase!=Phase::Warning && phase!=Phase::Strike) return;
        for (int tx : targets) {
            for (int i=0;i<60;i++) {
                double a = i*6.283185/60;
                box(dc,tx+int(RADIUS*cos(a)),targetY+int(RADIUS*sin(a)),4,4,accent());
            }
            box(dc,tx-12,targetY,25,2,accent());
            box(dc,tx,targetY-12,2,25,accent());
            if (phase==Phase::Strike) {
                for (int i=-60;i<=60;i+=3) {
                    int lx = tx+int(13*sin(i*0.14));
                    box(dc,lx-10,targetY+i,21,3,accent());
                    box(dc,lx-4,targetY+i,9,3,RGB(235,255,255));
                }
            }
        }
    }
    void paint(HDC dc) const override {
        COLORREF hull = showEffects && flashMs ? RGB(255,255,255) : RGB(72,106,213);
        for (int side : {-1,1}) {
            for (int i=0;i<6;i++) {
                int px=x+side*(18+10*i);
                box(dc,px-6,y+8-6*i,13,21,hull);
                box(dc,px-5,y+20-6*i,11,4,accent());
            }
            box(dc,x+side*52-7,y-30,15,50,hull);
            box(dc,x+side*52-4,y-25,9,36,accent());
            box(dc,x+side*52-3,y+11,7,15,RGB(222,249,255));
        }
        box(dc,x-21,y-24,43,48,hull);
        box(dc,x-14,y-32,29,66,accent());
        box(dc,x-10,y-21,21,40,RGB(15,38,98));
        for (int i=0;i<6;i++) box(dc,x+2-2*i,y-15+i*5,7,6,RGB(239,254,255));
    }
};

class HiveBoss final : public Boss {
    struct Drone { int x,y,dx,hp,id; };
    std::vector<Drone> drones;
    int serial = 0;
public:
    explicit HiveBoss(int rank) : Boss(rank) {}
    std::wstring name() const override { return L"蜂巢母舰"; }
    COLORREF accent() const override { return RGB(255,189,66); }
    const wchar_t* hint() const override { return L"击毁护航蜂机，避开炸弹落点的橙圈"; }
    const wchar_t* attackName() const override { return L"投弹"; }
    void addTargets(Targets& list) const override {
        Boss::addTargets(list);
        for (const auto& d:drones) list.push_back({d.x,d.y,d.id});
    }
    int droneCount() const { return int(drones.size()); }
    void intercept(std::vector<Bullet>& shots,const Player& player) override {
        for (auto& d : drones) {
            int beam=player.beamDamage(d.x,d.y,12,12);
            fx::impact(d.x,d.y,beam,d.id,false,fx::Ice);
            d.hp-=beam;
            for (auto& b : shots) {
                if (d.hp<=0) break;
                d.hp-=b.hit(d.x,d.y,12,12,d.id);
            }
            if (d.hp<=0) explode(d.x,d.y,10);
        }
        removeDrones();
    }
private:
    void removeDrones() {
        drones.erase(std::remove_if(drones.begin(),drones.end(),
            [](const Drone& d){ return d.hp<=0 || d.y>HEIGHT+12; }),drones.end());
    }
    void resizeExtras(int w,int h) override {
        for (auto& d : drones) {
            d.x=MulDiv(d.x,w,WIDTH);
            d.y=MulDiv(d.y,h,HEIGHT);
        }
    }
    void volley(Volley&) override {
        for (int i=0;i<=tier() && drones.size()<8;i++) {
            int offset = 2*i-tier();
            drones.push_back({x+offset*20,y+32,offset,2+tier(),-2-serial++});
        }
    }
    void updateExtras(Volley& out) override {
        for (auto& d : drones) {
            d.y+=3;
            d.x+=d.dx;
            if (d.x<14 || d.x>WIDTH-14) d.dx=-d.dx;
            if (d.y<225 && d.y+3>=225) {
                out.emplace_back(d.x,d.y+12,0);
                int inward = d.x<WIDTH/2 ? 2 : -2;
                out.emplace_back(d.x,d.y+12,inward);
                if (tier()>=2) out.emplace_back(d.x,d.y+12,-inward);
            }
            if (tier()==3 && d.y<340 && d.y+3>=340)
                out.emplace_back(d.x,d.y+12,0,7);
        }
        removeDrones();
    }
    bool specialHit(int px,int py) const override {
        for (const auto& d : drones)
            if (abs(px-d.x)<28 && abs(py-d.y)<26) return true;
        return false;
    }
    void strike(Volley& out) override {
        for (int tx : targets) {
            int dest = std::clamp(targetY,y+65,HEIGHT-40);
            out.emplace_back(tx,y+32,0,(dest-y-32)/70.0);
            out.back().armBomb(70);
        }
    }
    void paintAttack(HDC dc) const override {
        if (phase==Phase::Warning)
            for (int tx : targets) {
                int dest=std::clamp(targetY,y+65,HEIGHT-40);
                for (int i=0;i<32;i++)
                    box(dc,tx+int(64*cos(i*0.19635)),dest+int(64*sin(i*0.19635)),4,4,accent());
            }
        for (const auto& d : drones) {
            if(art::squadron.draw(dc,d.x-13,d.y-13,26,26,5)) continue;
            box(dc,d.x-12,d.y-4,25,8,accent());
            box(dc,d.x-5,d.y-11,11,22,RGB(239,118,41));
            box(dc,d.x-3,d.y-4,7,8,RGB(47,36,56));
        }
    }
    void paint(HDC dc) const override {
        COLORREF hull = showEffects && flashMs ? RGB(255,255,255) : RGB(211,107,42);
        box(dc,x-75,y-11,151,22,hull);
        for (int i=-2;i<=2;i++) {
            int cx=x+i*30, cy=y+abs(i)*6-6;
            box(dc,cx-14,cy-17,29,35,hull);
            box(dc,cx-9,cy-24,19,49,accent());
            box(dc,cx-10,cy-12,21,25,RGB(63,38,56));
            box(dc,cx-6,cy-7,13,15,i==0 ? RGB(255,251,209) : accent());
        }
        box(dc,x-12,y+19,25,15,hull);
    }
};

// 每三次轮换一轮，等级不重置。
inline std::unique_ptr<Boss> makeBoss(int level) {
    switch ((level-1)%3) {
        case 1: return std::make_unique<ThunderBoss>(level);
        case 2: return std::make_unique<HiveBoss>(level);
        default: return std::make_unique<FlameBoss>(level);
    }
}
