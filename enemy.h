#pragma once
#include "bullet.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

enum class Kind { Fighter, Scout, Transport, Tracker, Elite, Bomber, Sniper };
struct Profile {
    const wchar_t* name;
    const wchar_t* behavior;
    int unlock;
};
inline const Profile profiles[] = {
    {L"普通机", L"直线下落，经过射击线时双发射击，血量上限达到 5 时改为三向弹", 0},
    {L"侦察机", L"快速走 S 形，血量较低，不开火", 3},
    {L"运输机", L"斜向飞行，碰壁折返，击落必掉技能包", 5},
    {L"追踪机", L"向玩家横移，发射短时间修正方向的追踪弹", 8},
    {L"精英机", L"重装直飞，三倍血量，发射五向弹", 10},
    {L"轰炸机", L"缓慢左右巡航，投下会在红圈内爆炸的炸弹", 14},
    {L"狙击机", L"悬停瞄准，沿预警线发射高速弹，随后撤离", 20}
};
constexpr int KIND_COUNT = sizeof(profiles) / sizeof(profiles[0]);
inline int unlockAt(Kind k) { return profiles[static_cast<int>(k)].unlock; }


inline void drawElite(HDC dc, int x, int y, bool flash) {
    COLORREF armor = RGB(165,93,245), gold = RGB(255,207,89);
    if (flash) armor = gold = RGB(255,255,255);
    for (int side : {-1, 1}) {
        int px = x + side * 22;
        box(dc, px-3, y-29, 7, 14, gold);
        box(dc, px-7, y-18, 15, 34, armor);
        box(dc, px-3, y-12, 7, 23, RGB(76,40,138));
        box(dc, px-3, y+14, 7, 8, gold);
    }
    box(dc, x-34, y-8, 69, 11, armor);
    box(dc, x-16, y-14, 33, 28, armor);
    box(dc, x-9, y-23, 19, 47, RGB(207,155,255));
    box(dc, x-6, y+2, 13, 14, RGB(58,31,91));
    box(dc, x-4, y+5, 9, 8, gold);
    box(dc, x-5, y+24, 11, 7, gold);
}


// 基类统一负责出生、存活时间、血量和闪白。派生类可以改变飞行、射击和外观。
class Enemy {
private:
    int hp, maxHp, flashMs = 0;
protected:
    double x, y;
    int age = 0;
    bool fired = false;
    bool counterFired = false;
    virtual void move(double speed, int /*playerX*/) { y += speed; }
    virtual void attack(int, int, Volley& out) {
        if (!fired && y >= 90) {
            fired = true;
            for (int side : {-1, 1})
                out.emplace_back(x + side*10, y + radius, side*0.8);
            if (maxHp >= 5) out.emplace_back(x, y + radius, 0);
        }
    }
    virtual void paintWarning(HDC) const {}
    virtual void paint(HDC dc, bool flash) const {
        plane(dc, int(x), int(y), true, flash);
    }
    // 各机型使用相对机身中心的坐标绘制。
    void part(HDC dc, int left, int top, int w, int h, COLORREF color) const {
        box(dc, int(x)+left, int(y)+top, w, h, color);
    }
public:
    const Kind kind;
    const int lane, radius;
    Enemy(int lane, int health, Kind kind = Kind::Fighter, int radius = 20)
        : hp(health), maxHp(health), x((2*lane+1)*WIDTH/14), y(-radius),
          kind(kind), lane(lane), radius(radius) {}
    virtual ~Enemy() = default;

    int posX() const { return int(x); }
    int posY() const { return int(y); }
    int health() const { return hp; }
    void setStartY(int start) { y = start; }
    virtual void resize(double sx, double sy) { x *= sx; y *= sy; }
    void update(double speed, int px, int py, int ms, Volley& out, bool inferno=false) {
        flashMs = std::max(0, flashMs - ms);
        age++;
        move(speed, px);
        x = std::clamp(x, double(radius), double(WIDTH-radius));
        attack(px, py, out);
        // 第二轮按当前位置瞄准，发射后不追踪。贴身时跳过，避免无预警命中。
        if (inferno && !counterFired && y >= 180 &&
            (kind==Kind::Fighter || kind==Kind::Tracker || kind==Kind::Elite)) {
            counterFired=true;
            double dx=px-x, dy=py-y-radius, distance=std::hypot(dx,dy);
            if (distance<140 || dy<=0) return;
            for (double angle : {-0.22,0.0,0.22}) {
                double c=std::cos(angle), s=std::sin(angle);
                out.emplace_back(x,y+radius,7*(dx*c-dy*s)/distance,7*(dx*s+dy*c)/distance);
            }
        }
    }
    bool takeDamage(int damage, bool effects) {
        hp = std::max(0, hp - damage);
        if (effects) flashMs = 65;
        return hp == 0;
    }
    int points() const {
        int bonus = std::max(0, 100 - age / 10 * 5);
        return (100 + bonus) * (kind == Kind::Elite ? 3 : 1);
    }
    void draw(HDC dc) const {
        int r=radius+3;
        auto& sprite=flashMs>0 && showEffects ? art::hitEnemy : art::squadron;
        if(!sprite.draw(dc,posX()-r,posY()-r,2*r,2*r,int(kind))) paint(dc,showEffects && flashMs>0);
        else paintWarning(dc);
        int half = radius - 2, top = posY() - radius - 9;
        box(dc, posX()-half, top, 2*half, 4, RGB(78,44,59));
        box(dc, posX()-half, top, 2*half*hp/maxHp, 4, RGB(113,241,154));
    }
};

class Scout : public Enemy {
public:
    Scout(int lane, int hp) : Enemy(lane, (hp+1)/2, Kind::Scout, 15) {}
protected:
    void move(double speed, int) override {
        y += speed * 1.35;
        double center = (2*lane+1)*WIDTH/14.0;
        double amplitude = std::min(60.0, WIDTH/14.0 - radius);
        x = center + amplitude * std::sin(age * 0.065);
    }
    void attack(int, int, Volley&) override {}  // 侦察机只飞行
    void paint(HDC dc, bool flash) const override {
        auto c = flash ? RGB(255,255,255) : RGB(98,242,132);
        for (int i=0; i<5; i++) part(dc,-15+3*i,-10+5*i,30-6*i,5,c);
        part(dc,-3,-15,6,19,RGB(26,76,76));
        part(dc,-2,5,4,7,RGB(234,255,178));
    }
};

class Transport : public Enemy {
    int direction;
public:
    Transport(int lane, int hp) : Enemy(lane,hp,Kind::Transport,23),
        direction(lane < 3 ? 1 : -1) {}
protected:
    void move(double speed, int) override {
        y += speed * 0.85;
        x += direction * 1.6;
        if (x <= radius || x >= WIDTH-radius) direction = -direction;
    }
    void attack(int, int, Volley&) override {}
    void paint(HDC dc, bool flash) const override {
        auto c = flash ? RGB(255,255,255) : RGB(255,216,69);
        part(dc,-23,-9,46,17,c);
        part(dc,-13,-18,26,36,c);
        part(dc,-9,-12,18,19,RGB(95,76,30));
        part(dc,-6,-5,12,4,c);
        part(dc,-2,-9,4,12,c);
        part(dc,-7,11,14,4,RGB(57,91,126));
    }
};

class Tracker : public Enemy {
public:
    Tracker(int lane, int hp) : Enemy(lane,hp,Kind::Tracker,20) {}
protected:
    void move(double speed, int px) override {
        y += speed;
        if (y > 0 && y < HEIGHT*0.65) x += std::clamp(px-x, -1.6, 1.6);
    }
    void attack(int, int, Volley& out) override {
        if (!fired && y >= 110) {
            fired = true;
            out.emplace_back(x,y+20,0,5);
            out.back().trackFor(46);
            for (int side : {-1, 1})
                out.emplace_back(x + side*12, y + 16, side*1.5, 5);
        }
    }
    void paint(HDC dc, bool flash) const override {
        auto c = flash ? RGB(255,255,255) : RGB(68,132,255);
        part(dc,-19,-6,38,12,c);
        for (int side : {-1,1}) part(dc,side*15-4,-15,8,31,c);
        part(dc,-6,-16,12,36,c);
        part(dc,-3,-6,6,13,RGB(249,87,139));
    }
};

class Elite : public Enemy {
public:
    Elite(int lane, int hp) : Enemy(lane,3*hp,Kind::Elite,32) {}
protected:
    void move(double speed, int) override { y += speed * 0.75; }
    void attack(int, int, Volley& out) override {
        if (!fired && y >= 90) {
            fired = true;
            for (int i=-2; i<=2; i++)
                out.emplace_back(x+i*12, y+(i==0 ? 32 : 12), i*1.5);
        }
    }
    void paint(HDC dc, bool flash) const override { drawElite(dc,posX(),posY(),flash); }
};

class Bomber : public Enemy {
public:
    Bomber(int lane, int hp) : Enemy(lane,2*hp,Kind::Bomber,27) {}
protected:
    void move(double speed, int) override {
        y += speed * 0.7;
        x = (2*lane+1)*WIDTH/14.0 + 24 * std::sin(age * 0.035);
    }
    void attack(int, int py, Volley& out) override {
        if (!fired && y >= 105) {
            fired = true;
            double target = std::clamp(double(py), y+40, double(HEIGHT-40));
            out.emplace_back(x,y+24,0,(target-y-24)/85);
            out.back().armBomb(85);
        }
    }
    void paint(HDC dc, bool flash) const override {
        auto c = flash ? RGB(255,255,255) : RGB(255,132,46);
        part(dc,-27,-10,54,20,c);
        for (int side : {-1,1}) {
            part(dc,side*19-5,-18,10,35,c);
            part(dc,side*19-3,-12,6,24,RGB(100,52,39));
        }
        part(dc,-10,-22,20,44,c);
        part(dc,-6,-5,12,17,RGB(93,34,45));
        part(dc,-4,0,8,8,RGB(255,228,107));
    }
};

class Sniper : public Enemy {
    int aimFrames = 0;
    double targetX = 0, targetY = 0;
public:
    Sniper(int lane, int hp) : Enemy(lane,hp,Kind::Sniper,21) {}
    void resize(double sx, double sy) override {
        Enemy::resize(sx,sy);
        targetX *= sx;
        targetY *= sy;
    }
protected:
    void move(double speed, int) override {
        if (aimFrames == 0 || fired) y += speed;
    }
    void attack(int px, int py, Volley& out) override {
        if (fired || (aimFrames == 0 && y < 115)) return;
        if (aimFrames == 0) { targetX = px; targetY = py; }
        if (++aimFrames == 60) {
            double dx = targetX-x, dy = targetY-y;
            double len = std::hypot(dx,dy);
            if (len < 1) { dx=0; dy=1; len=1; }
            out.emplace_back(x,y,10*dx/len,10*dy/len);
            fired = true;
        }
    }
    void paintWarning(HDC dc) const override {
        if (aimFrames > 0 && !fired) {
            for (int i=1; i<=40; i++)
                box(dc,int(x+(targetX-x)*i/40),int(y+(targetY-y)*i/40),3,3,RGB(255,92,109));
            box(dc,int(targetX)-9,int(targetY),19,2,RGB(255,92,109));
            box(dc,int(targetX),int(targetY)-9,2,19,RGB(255,92,109));
        }
    }
    void paint(HDC dc, bool flash) const override {
        paintWarning(dc);
        auto c = flash ? RGB(255,255,255) : RGB(202,218,243);
        part(dc,-21,-9,42,8,c);
        part(dc,-8,-17,16,26,c);
        part(dc,-3,6,6,16,c);
        part(dc,-4,-9,8,10,RGB(239,53,98));
    }
};

// 创建真实的派生类对象，调用者只需要保存一个指向基类的智能指针。
inline std::unique_ptr<Enemy> makeEnemy(Kind kind, int lane, int hp) {
    switch (kind) {
        case Kind::Scout:     return std::make_unique<Scout>(lane,hp);
        case Kind::Transport: return std::make_unique<Transport>(lane,hp);
        case Kind::Tracker:   return std::make_unique<Tracker>(lane,hp);
        case Kind::Elite:     return std::make_unique<Elite>(lane,hp);
        case Kind::Bomber:    return std::make_unique<Bomber>(lane,hp);
        case Kind::Sniper:    return std::make_unique<Sniper>(lane,hp);
        default:              return std::make_unique<Enemy>(lane,hp);
    }
}
