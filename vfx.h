#pragma once
#include "object_pool.h"
#include "fx_art.h"
#include <cstdio>

inline bool showDamage=true,shakeEnabled=true;
struct Blast {
    int x=0,y=0,size=0;
    Animation animation{art::burst,40,false};
};
inline ObjectPool<Blast,32> blasts;

namespace fx {
struct Spark {
    double x,y,vx,vy;
    int left,life;
    Tint tint;
    bool metal;
};
struct Ring {int x,y,radius,left,life;Tint tint;};
struct Number {int x,y,amount,target,age;bool crit;int lane;};
inline ObjectPool<Spark,1024> particles;
inline ObjectPool<Ring,40> rings;
inline ObjectPool<Number,96> numbers;
inline unsigned seed=731;
inline double roll(){
    seed=1664525u*seed+1013904223u;
    return double(seed>>8)/16777216.;
}
struct Camera {
    int left=0,duration=1,power=0;
    void kick(int px,int ms){
        if(!shakeEnabled || px*duration<power*left)return;
        power=px;left=duration=ms;
    }
    POINT offset() const {
        if(!shakeEnabled || !left)return {0,0};
        double a=double(left)/duration,scale=power*a*a;
        int t=duration-left;
        return {LONG(std::lround(scale*std::cos(t*.166))),LONG(std::lround(scale*std::sin(t*.117+.7)))};
    }
};
inline Camera camera;
struct Finale {int x=0,y=0,elapsed=0,next=0;bool active=false;};
inline Finale finale;

inline void spray(int x,int y,int count,Tint tint,double speed,bool debris=false){
    if(!showEffects)return;
    for(int i=0;i<count;++i){
        double angle=(i+roll())*6.283185/count;
        double v=speed*(.32+roll()*.82);
        bool metal=debris && i%5==0;
        int life=int((metal?470:120)+roll()*(debris?370:145));
        if(!particles.add({double(x),double(y),std::cos(angle)*v,std::sin(angle)*v-(metal?70:0),
                          life,life,tint,metal}))break;
    }
}
inline void pulse(int x,int y,int radius,int ms,Tint tint){
    if(showEffects)rings.add({x,y,radius,ms,ms,tint});
}
inline void explosion(int x,int y,int n){
    if(!showEffects)return;
    if(n>=20 && art::burst.count())blasts.add({x,y,n*2+30});
    spray(x,y,n,Fire,n>=36?335:228,true);
    spray(x,y,n/2,Gold,345);
    if(n>=36)pulse(x,y,100,420,Gold);
}
inline void number(int x,int y,int amount,int id,bool crit){
    if(!showDamage || amount<=0)return;
    // 短时间内同目标、同暴击类型的齐射合并，防止霰弹和激光遮住弹幕。
    Number* latest=nullptr;
    for(auto& text:numbers){
        if(text.target!=id || text.crit!=crit)continue;
        if(text.age<95){text.amount+=amount;return;}
        if(!latest || text.age<latest->age)latest=&text;
    }
    int lane=latest?(latest->lane+1)%3:0;
    int offset=(crit?1:-1)*(43+lane*(crit?39:26));
    int anchor=std::clamp(x,105,WIDTH-143);
    numbers.add({anchor+offset,std::clamp(y-13,93,HEIGHT-90),amount,id,0,crit,lane});
}
inline void impact(int x,int y,int amount,int id,bool crit,Tint color,bool rail=false){
    if(amount<=0)return;
    number(x,y,amount,id,crit);
    if(rail)camera.kick(4,135);
    spray(x,y,rail?15:crit?9:4,crit?Gold:color,rail?380:186);
    if(rail || crit)pulse(x,y,rail?58:29,rail?235:155,crit?Gold:color);
}
inline void beginFinale(int x,int y){
    if(!showEffects){camera={};return;}
    camera.kick(6,290);
    finale={x,y,0,1,true};
    explosion(x-48,y,42);
}
inline void tick(int ms){
    camera.left=std::max(0,camera.left-ms);
    blasts.update([&](Blast& b){b.animation.update(ms);return !b.animation.finished();});
    numbers.update([&](Number& n){n.age+=ms;return n.age<(n.crit?510:395);});
    rings.update([&](Ring& r){r.left-=ms;return r.left>0;});
    double dt=ms*.001,drag=std::exp(-2.1*dt);
    particles.update([&](Spark& p){
        p.left-=ms;
        if(p.left<=0)return false;
        p.vx*=drag;p.vy=p.vy*drag+(p.metal?475:105)*dt;
        p.x+=p.vx*dt;p.y+=p.vy*dt;
        return true;
    });
    if(!finale.active)return;
    finale.elapsed+=ms;
    constexpr int times[]={0,95,190,280,380};
    constexpr int dx[]={-48,55,-20,27,0},dy[]={0,12,-17,-14,4};
    while(finale.next<5 && finale.elapsed>=times[finale.next]){
        int i=finale.next++;
        explosion(finale.x+dx[i],finale.y+dy[i],i==4?69:36);
        if(i==4){
            pulse(finale.x,finale.y,176,380,Ice);
            camera.kick(7,310);
        }
    }
    if(finale.elapsed>=800){finale.active=false;camera={};}
}
inline void clearParticles(){
    particles.clear();rings.clear();blasts.clear();finale={};
}
inline void reset(){
    clearParticles();numbers.clear();camera={};
}
inline void resize(int w,int h){
    auto scale=[=](auto& p){p.x=p.x*double(w)/WIDTH;p.y=p.y*double(h)/HEIGHT;};
    for(auto& p:particles)scale(p);
    for(auto& b:blasts)scale(b);
    for(auto& r:rings)scale(r);
    for(auto& n:numbers)scale(n);
    scale(finale);
}

inline void drawParticles(HDC dc){
    if(!showEffects)return;
    for(auto& b:blasts){
        glow(dc,b.x,b.y,b.size*3/4,Fire,BYTE(225-20*std::max(0,b.animation.frame())));
        b.animation.draw(dc,b.x-b.size/2,b.y-b.size/2,b.size,b.size);
    }
    auto previous=SelectObject(dc,GetStockObject(DC_PEN));
    COLORREF oldPen=GetDCPenColor(dc);
    for(const Ring& r:rings){
        double life=double(r.left)/r.life,rad=r.radius*(1.-life*life);
        glow(dc,r.x,r.y,int(r.radius*.79),r.tint,BYTE(210*life));
        COLORREF c=mix(RGB(42,48,73),palette[r.tint],life);
        for(int i=0;i<64;++i){
            if((i+int(life*8))%16==0)continue;
            double a=i*.09817477,b=a+.1;
            SetDCPenColor(dc,i%8?c:mix(c,RGB(255,248,211),life));
            MoveToEx(dc,r.x+int(rad*std::cos(a)),r.y+int(rad*std::sin(a)),nullptr);
            LineTo(dc,r.x+int(rad*std::cos(b)),r.y+int(rad*std::sin(b)));
        }
    }
    for(const auto& p:particles){
        int x=int(p.x),y=int(p.y);
        double f=double(p.left)/p.life;
        auto tone=palette[p.tint];
        if(p.metal){
            int s=2+int(f*4);
            box(dc,x-s/2,y-s/2,s,s,RGB(58,64,84));
            box(dc,x-s/2,y-s/2,s,2,mix(RGB(92,99,132),tone,f));
        }else{
            SetDCPenColor(dc,mix(RGB(51,37,55),tone,f));
            MoveToEx(dc,x-int(p.vx*.075*f),y-int(p.vy*.075*f),nullptr);
            LineTo(dc,x,y);
            if(f>.58)glow(dc,x,y,7,p.tint,150);
            box(dc,x-1,y-1,f>.55?3:2,2,mix(tone,RGB(255,255,241),f));
        }
    }
    SetDCPenColor(dc,oldPen);SelectObject(dc,previous);
}
inline void drawNumbers(HDC dc){
    if(!showDamage || numbers.empty())return;
    int saved=SaveDC(dc);
    SetTextAlign(dc,TA_CENTER|TA_TOP);SetBkMode(dc,TRANSPARENT);
    for(auto& n:numbers){
        double t=n.age/(n.crit?510.:395.);
        int y=std::max(n.target==0?67:32,n.y-int(t*57));
        SelectObject(dc,brushes().digits[n.crit]);
        wchar_t buf[24];
        int len=std::swprintf(buf,24,n.crit?L"%d!":L"%d",n.amount);
        SetTextColor(dc,RGB(12,10,33));
        for(auto d:{POINT{-1,0},POINT{1,0},POINT{0,2},POINT{0,-1}})
            TextOutW(dc,n.x+d.x,y+d.y,buf,len);
        SetTextColor(dc,mix(n.crit?RGB(255,211,56):RGB(245,252,255),RGB(105,112,140),t*t));
        TextOutW(dc,n.x,y,buf,len);
    }
    RestoreDC(dc,saved);
}
inline std::wstring settingsPath;
inline bool writeError=false;
inline void loadOptions(const std::wstring& path){
    settingsPath=path;
    FILE* file=_wfopen(path.c_str(),L"r");
    if(!file)return;
    int s,e,n,k;
    if(fscanf(file,"%d %d %d %d",&s,&e,&n,&k)==4 &&
       (s==0||s==1) && (e==0||e==1) && (n==0||n==1) && (k==0||k==1)){
        scrollStars=s;showEffects=e;showDamage=n;shakeEnabled=k;
    }
    fclose(file);
}
inline void saveOptions(){
    if(settingsPath.empty())return;
    FILE* file=_wfopen(settingsPath.c_str(),L"w");
    writeError=true;
    if(!file)return;
    int result=fprintf(file,"%d %d %d %d\n",scrollStars,showEffects,showDamage,shakeEnabled);
    writeError=fclose(file)!=0 || result<0;
}
}
inline void explode(int x,int y,int count){fx::explosion(x,y,count);}
inline void updateSparks(int ms){fx::tick(ms);}
inline void drawSparks(HDC dc){fx::drawParticles(dc);fx::drawNumbers(dc);}
