#pragma once
#include "effects.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

struct Target { int x,y,id; };
using Targets = std::vector<Target>;
// 仅当帧使用返回值，不跨帧保存容器元素的指针。Boss 本体 ID 为 0。
inline const Target* droneTarget(const Targets& targets,double x,double y) {
    const Target* best=nullptr;
    double distance=0;
    for(const auto& t:targets){
        if(t.y<0 || t.y>=HEIGHT || t.x<0 || t.x>=WIDTH)continue;
        if(t.id==0)return &t;
        double dx=t.x-x,dy=t.y-y,d=dx*dx+dy*dy;
        if(!best || d<distance){distance=d;best=&t;}
    }
    return best;
}
enum class Shot { Round, Pellet, Missile, Ray, Rail, Seeker };

// 武器负责创建，弹体自己保存弹道与命中记录。切枪不会改变已经发射的子弹。
class Bullet {
    double x,y,vx,vy;
    int damage, age=0, hits=0, limit;
    bool critical;
    Shot kind;
    std::array<int,6> touched{};
    int bossBonus;

    bool alreadyHit(int id) const {
        for (int i=0;i<hits;i++) if (touched[i]==id) return true;
        return false;
    }
    void steer(const Targets& targets) {
        const Target* nearest = nullptr;
        double best = 1e9;
        for (const auto& t : targets) {
            if (t.y<0 || t.y>y || alreadyHit(t.id)) continue;
            double d = std::hypot(t.x-x,t.y-y);
            if (d<best) { best=d; nearest=&t; }
        }
        if (nearest && best>0) {
            // 限制每帧的转向幅度，保持前进。
            vx += std::clamp((nearest->x-x)*10/best-vx,-1.4,1.4);
            vy = -std::max(2.0,std::sqrt(std::max(0.0,100-vx*vx)));
        } else { vx*=0.9; vy=-9; }
    }
public:
    Bullet(int x,int y,int damage,bool pierce=false,bool critical=false,
           Shot kind=Shot::Round,double vx=0,double vy=-10,int extraPierce=0,int vsBoss=0)
        : x(x),y(y),vx(vx),vy(vy),damage(damage),
          limit((kind==Shot::Rail ? 3 : 1)+int(pierce)+std::clamp(extraPierce,0,2)),critical(critical),kind(kind),bossBonus(vsBoss) {}
    void update(const Targets& targets = {}) {
        age++;
        if(kind==Shot::Seeker){
            if(auto t=droneTarget(targets,x,y)){
                double dx=t->x-x,dy=t->y-y,scale=10/std::max(10.,std::hypot(dx,dy));
                vx=dx*scale;vy=dy*scale;
            }
        }
        if (kind==Shot::Missile) steer(targets);
        if (kind!=Shot::Ray) { x+=vx; y+=vy; }
    }
    bool expired() const {
        return ((kind==Shot::Seeker || kind==Shot::Round) && age>180) || y>=HEIGHT || y<0 || x<0 || x>=WIDTH || (kind==Shot::Ray ? age>1 : hits>=limit)
            || (kind==Shot::Pellet && age>42);
    }
    int hit(int cx,int cy,int halfW,int halfH,int target=0) {
        if (expired() || cy<0 || std::abs(x-cx)>halfW+(kind==Shot::Ray ? 3:0)) return 0;
        if (kind==Shot::Ray) {
            if (cy-halfH>y) return 0; // 一次光束脉冲对每个目标查询一次
        } else {
            // 高速电磁弹检查上一帧到当前帧经过的整段距离。
            double top=y, bottom=kind==Shot::Rail && age>0 ? y-vy : y;
            if (cy+halfH<top || cy-halfH>bottom || alreadyHit(target)) return 0;
            touched[hits++]=target;
        }
        fx::Tint tint=kind==Shot::Rail || kind==Shot::Seeker?fx::Plasma:
            kind==Shot::Ray?fx::Ice:kind==Shot::Missile?fx::Green:fx::Fire;
        int applied=damage+(target==0?bossBonus:0);
        fx::impact(cx,cy,applied,target,critical,tint,kind==Shot::Rail);
        if(kind==Shot::Missile || kind==Shot::Seeker)fx::pulse(cx,cy,40,180,tint);
        return applied;
    }
    void resize(int w,int h) {
        x*=double(w)/WIDTH;
        y*=double(h)/HEIGHT;
    }
    void draw(HDC dc) const {
        if (expired() || kind==Shot::Ray) return;
        int px=int(x),py=int(y);
        COLORREF core=critical ? RGB(255,101,170):RGB(255,246,196);
        if(!critical && (kind==Shot::Round || kind==Shot::Pellet)
           && art::bolts.draw(dc,px-10,py-14,20,28,int(kind))) return;
        if(kind==Shot::Missile || kind==Shot::Rail)
            art::bolts.draw(dc,px-15,py-18,30,36,int(kind));
        switch (kind) {
        case Shot::Round:
            box(dc,px-2,py,5,10,RGB(230,151,35));
            box(dc,px-1,py-6,3,12,core);
            break;
        case Shot::Pellet:
            box(dc,px-3,py-3,7,7,RGB(255,117,42));
            box(dc,px-1,py-2,3,4,core);
            break;
        case Shot::Seeker:
            for(int i=1;i<=5;++i)
                box(dc,int(x-vx*i*.55)-2,int(y-vy*i*.55)-2,5,5,RGB(160-i*20,90-i*12,255-i*22));
            box(dc,px-4,py-4,9,9,RGB(193,111,255));
            box(dc,px-2,py-2,5,5,RGB(248,235,255));
            break;
        case Shot::Missile:
            for(int i=1;i<=6;i++)
                box(dc,int(x-vx*i*0.6)-1,int(y-vy*i*0.6),3,4,RGB(20,200-i*24,122-i*12));
            box(dc,px-5,py,11,5,RGB(65,237,138));
            box(dc,px-2,py-7,5,13,core);
            break;
        case Shot::Rail:
            box(dc,px-4,py,9,39,RGB(76,51,134));
            box(dc,px-2,py-9,5,38,RGB(195,101,255));
            box(dc,px-1,py-6,3,24,core);
            break;
        case Shot::Ray: break;
        }
    }
};

// 敌弹独立飞行，敌机被击毁后仍可命中。
class EnemyBullet {
    static constexpr int BLAST_RADIUS = 64;
    double x, y, dx, dy;
    int tracking = 0, fuse = 0;
    bool spent = false;
public:
    EnemyBullet(double x, double y, double dx, double dy = 6)
        : x(x), y(y), dx(dx), dy(dy) {}
    void trackFor(int frames) { tracking = frames; }
    bool intercept(int cx,int cy,int radius){
        if(expired() || std::hypot(x-cx,y-cy)>radius)return false;
        spent=true;
        fx::spray(int(x),int(y),8,fx::Ice,195);
        return true;
    }
    void armBomb(int frames) { fuse = frames; }
    void resize(int w, int h) {
        x *= double(w)/WIDTH;
        y *= double(h)/HEIGHT;
        if (fuse) dy *= double(h)/HEIGHT;
    }
    bool expired() const { return spent || y > HEIGHT || y < 0 || x < 0 || x > WIDTH; }

    // 返回本次是否命中。是否扣命由玩家的无敌状态决定。
    bool update(int px, int py, bool practice = false) {
        if (spent) return false;
        if (tracking > 0) {
            dx = std::clamp(dx + std::clamp((px-x)*0.01,-0.22,0.22), -3.0, 3.0);
            tracking--;
        }
        x += dx;
        y += dy;
        if (fuse > 0) {
            if (--fuse > 0) return false;
            explode(int(x), int(y), 36);
            spent = true;
            return !practice && std::hypot(px-x,py-y) <= BLAST_RADIUS;
        }
        if (!practice && std::abs(px-x)<=20 && std::abs(py-y)<=22) {
            spent = true;
            return true;
        }
        return false;
    }
    void draw(HDC dc) const {
        if (expired()) return;
        if (fuse) {
            int target = int(y+dy*fuse);
            COLORREF ring = fuse < 25 ? RGB(255,72,68) : RGB(242,162,58);
            for (int i=0; i<48; i++) {
                double angle = i*6.283185/48;
                box(dc,int(x)+int(BLAST_RADIUS*cos(angle)),target+int(BLAST_RADIUS*sin(angle)),3,3,ring);
            }
            box(dc,int(x)-6,int(y)-6,13,13,ring);
            box(dc,int(x)-3,int(y)-3,7,7,RGB(92,31,33));
        } else if(!art::bolts.draw(dc,int(x)-13,int(y)-15,26,30,tracking ? 6 : 5)) box(dc,int(x)-3,int(y)-6,7,13,tracking ? RGB(255,84,187) : RGB(255,70,80));
    }
};
using Volley = std::vector<EnemyBullet>;
