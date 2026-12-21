#pragma once
#include "player.h"
#include <cstdlib>

class Item {
public:
    enum class Type { Shot, Damage, Rate, Life, Shield };
private:
    static constexpr int DROP_PERCENT = 35, LIFE_DROP_PERCENT = 5;
    int x, y;
    Type type;
    bool collected = false;
public:
    Item(int x,int y,Type type) : x(x), y(y), type(type) {}
    Type kind() const { return type; }
    void resize(int w,int h) {
        x = MulDiv(x,w,WIDTH);
        y = MulDiv(y,h,HEIGHT);
    }
    // 静态函数：决定是否创建一个新道具时，还没有任何道具实例。
    static void drop(std::vector<Item>& out,int x,int y,const Player& p,bool guaranteed = false) {
        int roll = rand()%100;
        if (!guaranteed && roll >= DROP_PERCENT) {
            if (roll < DROP_PERCENT + LIFE_DROP_PERCENT && p.lifeCount() < p.maxLives())
                out.emplace_back(x,y,Type::Life);
            return;
        }
        Type choices[3];
        int n = 0;
        if (p.shotCount() < Player::MAX_SHOTS) choices[n++] = Type::Shot;
        if (p.shotDamage() < Player::MAX_DAMAGE) choices[n++] = Type::Damage;
        if (p.fireRate() < Player::MAX_RATE) choices[n++] = Type::Rate;
        if (n > 0) out.emplace_back(x,y,choices[rand()%n]);
        else if (guaranteed) out.emplace_back(x,y,Type::Shield);
    }
    bool update(Player& p) {
        if (expired()) return false;
        y += 2;
        int dx = p.posX()-x, dy = p.posY()-y;
        if (p.upgrades().level(Perk::Magnet) && std::hypot(dx,dy) <= 180) {
            x += std::clamp(dx,-8,8);
            y += std::clamp(dy,-8,8);
        }
        if (abs(p.posX()-x)>30 || abs(p.posY()-y)>30) return false;
        switch (type) {
            case Type::Shot:   p.addShot(); break;
            case Type::Damage: p.addDamage(); break;
            case Type::Rate:   p.addRate(); break;
            case Type::Life:   p.addLife(); break;
            case Type::Shield: p.grantShield(); break;
        }
        collected = true;
        return true;
    }
    bool expired() const { return collected || y > HEIGHT+14; }
    fx::Tint tint() const {
        constexpr fx::Tint t[]={fx::Ice,fx::Gold,fx::Green,fx::Pink,fx::Plasma};
        return t[int(type)];
    }
    void draw(HDC dc) const {
        if (expired()) return;
        const COLORREF colors[] = {RGB(65,235,232),RGB(255,184,62),RGB(137,255,118),
                                   RGB(255,95,146),RGB(201,159,255)};
        const wchar_t* names[] = {L"弹+",L"攻+",L"速+",L"命+",L"盾+"};
        int i = static_cast<int>(type);
        int bob=showEffects?int(3*std::sin(skyMs*.005+x)):0;
        int saved=SaveDC(dc);
        OffsetViewportOrgEx(dc,0,bob,nullptr);
        if(showEffects){
            fx::glow(dc,x,y,38+bob,tint(),215);
            for(int n=0;n<5;++n){
                double a=skyMs*.003+1.25664*n;
                box(dc,x+int(22*std::cos(a)),y+int(18*std::sin(a)),2,2,colors[i]);
            }
        }
        box(dc,x-15,y-12,30,24,colors[i]);
        box(dc,x-13,y-10,26,20,RGB(10,19,39));
        COLORREF old = SetTextColor(dc,colors[i]);
        label(dc,x-11,y-8,names[i]);
        SetTextColor(dc,old);
        RestoreDC(dc,saved);
    }
};
