#pragma once
#include "bullet.h"

// 引用让技能能修改玩家位置和敌弹列表，不需要复制整个游戏。
struct CastContext {
    int& x;
    int& y;
    Volley& enemyBullets;
};

class Skill {
private:
    int cooldownLeft = 0;  // 离下次可用还有多久
    int activeLeft = 0;    // 当前效果还能持续多久
protected:
    virtual void onCast(CastContext&) {}
    virtual void onTick(int /*本帧有效毫秒数*/) {}
public:
    const int hotkey;
    const wchar_t* const title;
    const int baseCooldown,baseDuration;
    int cooldownMs,durationMs;
    void configure(int percent,int discount,int extra) {
        cooldownMs=baseCooldown*percent/100-discount;
        durationMs=baseDuration+extra;
    }

    Skill(int keyCode, const wchar_t* name, int cd, int duration)
        : hotkey(keyCode), title(name), baseCooldown(cd), baseDuration(duration), cooldownMs(cd), durationMs(duration) {}
    virtual ~Skill() = default;
    virtual void draw(HDC dc, int x, int y) const = 0;

    int remaining() const { return cooldownLeft; }
    int effectTime() const { return activeLeft; }
    bool active() const { return activeLeft > 0; }
    bool ready() const { return cooldownLeft == 0 && !active(); }

    bool tryCast(CastContext ctx) {
        if (!ready()) return false;
        cooldownLeft = cooldownMs;
        activeLeft = durationMs;
        onCast(ctx);
        return true;
    }

    void update(int ms) {
        // 例如效果只剩 5 毫秒，即使这一帧过去 16 毫秒，也只算 5 毫秒。
        onTick(std::min(ms, activeLeft));
        activeLeft = std::max(0, activeLeft - ms);
        cooldownLeft = std::max(0, cooldownLeft - ms);
    }

    virtual void reset() { cooldownLeft = activeLeft = 0; }
};

class DashSkill : public Skill {
    int fromX = 0, fromY = 0;
    void onCast(CastContext& ctx) override {
        fromX = ctx.x;
        fromY = ctx.y;
        int dx = int(key('D') || key(VK_RIGHT)) - int(key('A') || key(VK_LEFT));
        int dy = int(key('S') || key(VK_DOWN)) - int(key('W') || key(VK_UP));
        if (dx == 0 && dy == 0) dy = -1;
        int distance = (dx && dy) ? 85 : 120;  // 斜向位移约为 85 × √2
        ctx.x = std::clamp(ctx.x + dx * distance, 20, WIDTH-20);
        ctx.y = std::clamp(ctx.y + dy * distance, 55, HEIGHT-95);
    }
public:
    DashSkill() : Skill(VK_SHIFT, L"Shift 闪避", 3000, 250) {}
    void draw(HDC dc, int x, int y) const override {
        for (int i=1; i<=8; i++) {
            int k = i*effectTime();
            int px = x + (fromX-x)*k/(8*durationMs);
            int py = y + (fromY-y)*k/(8*durationMs);
            box(dc,px-8,py-2,16,4,RGB(45,208-i*16,255-i*14));
        }
    }
};

class ClearSkill : public Skill {
    void onCast(CastContext& ctx) override { ctx.enemyBullets.clear(); }
public:
    // 清弹在按下时完成，之后的 450 毫秒只播放扩散光环。
    ClearSkill() : Skill('Q', L"Q 清屏", 20000, 450) {}
    void draw(HDC dc, int x, int y) const override {
        double radius = std::hypot(WIDTH, HEIGHT)*(durationMs-effectTime())/durationMs;
        for (int i=0; i<180; i++) {
            double a = i*6.283185/180;
            box(dc,x+int(radius*cos(a)),y+int(radius*sin(a)),5,5,RGB(255,205,92));
        }
    }
};

class ShieldSkill : public Skill {
public:
    ShieldSkill() : Skill('E', L"E 护盾", 30000, 5000) {}
    void draw(HDC dc, int x, int y) const override {
        if(art::shield.draw(dc,x-36,y-36,72,72)) return;
        for (int i=0; i<60; i++) {
            double a = i*6.283185/60 + effectTime()*0.001;
            COLORREF color = i%5 ? RGB(63,232,216) : RGB(218,255,255);
            box(dc,x+int(29*cos(a))-1,y+int(29*sin(a))-1,3,3,color);
        }
    }
};

class LaserSkill : public Skill {
    static constexpr int INTERVAL = 100;
    static constexpr int HALF_WIDTH = 18;
    int accumulated = 0, pulses = 0;
    void onCast(CastContext&) override { accumulated = pulses = 0; }
    void onTick(int activeMs) override {
        accumulated += activeMs;
        pulses = accumulated / INTERVAL;
        accumulated %= INTERVAL;
    }
public:
    LaserSkill() : Skill(VK_SPACE, L"空格 激光", 45000, 2000) {}
    void reset() override {
        Skill::reset();
        accumulated = pulses = 0;
    }
    // 同一帧可以命中多架飞机，查询伤害不会消耗脉冲。
    int damageAt(int px, int py, int x, int y, int halfW, int halfH, int bonus = 0) const {
        if (y < 0 || y-halfH > py-20 || abs(px-x) > HALF_WIDTH+halfW) return 0;
        return pulses * (4 + bonus);
    }
    void draw(HDC dc, int x, int y) const override {
        int height = y-20-30;  // 顶部 30 像素留给状态栏
        if (height <= 0) return;
        if(art::beams.draw(dc,x-30,30,61,height,1)){
            art::beams.draw(dc,x-13,30,27,height,0);
            return;
        }
        box(dc,x-HALF_WIDTH,30,2*HALF_WIDTH+1,height,RGB(57,54,158));
        box(dc,x-12,30,25,height,RGB(132,96,255));
        box(dc,x-6,30,13,height,RGB(128,226,255));
        box(dc,x-2,30,5,height,RGB(255,255,255));
    }
};
