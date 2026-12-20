#pragma once
// Stage 和 SectorState 在 stage.h 中定义。地图只返回位移、操纵倍率和碰撞结果。
namespace frontier {
using physics::Vec;
inline constexpr double tau=6.283185307179586;
inline void disc(HDC dc,Vec p,int radius,COLORREF color){
    for(int y=-radius;y<=radius;++y){
        int w=int(std::sqrt(radius*radius-y*y));
        box(dc,int(p.x)-w,int(p.y)+y,2*w+1,1,color);
    }
}
inline void badge(HDC dc,const std::wstring& text,COLORREF color){
    box(dc,10,80,170,24,RGB(9,18,40));
    box(dc,10,80,3,24,color);
    auto old=SetTextColor(dc,color);
    label(dc,21,85,text);
    SetTextColor(dc,old);
}
}

class GravityStage final:public Stage {
    using Vec=physics::Vec;
public:
    GravityStage():Stage(L"黑洞边界",L"要塞残骸暴露了跃迁航道，穿越引力井追击逃逸舰队。",L"引力持续牵引战机 · 避开黑色核心，必要时用闪避脱离",32,6,200,5){}
    Kind spawn(int n) const override {return n%6==0?Kind::Elite:n%4==0?Kind::Transport:n%2?Kind::Tracker:Kind::Scout;}
    static Vec center(int ms){
        return {WIDTH*(.5+.205*std::sin(ms*.00052)),HEIGHT*(.54+.093*std::sin(ms*.00083))};
    }
    physics::Motion motion(SectorState& s,int dt,Vec pilot) const override {
        Vec drift{};
        // 半隐式欧拉积分。每步不超过 8 ms，遇到长卡顿最多补算 100 ms。
        for(int left=std::min(dt,100);left>0;left-=8){
            double h=std::min(8,left)*.001;
            Vec a=physics::gravity(center(s.ms-left)-(pilot+drift));
            s.velocity=((s.velocity+a*h)*std::exp(-2.6*h)).capped(125);
            drift=drift+s.velocity*h;
        }
        return {drift,1};
    }
    bool update(SectorState& s,int,int x,int y) const override {
        return (center(s.ms)-Vec{double(x),double(y)}).length()<=32;
    }
    void draw(HDC dc,const SectorState& s) const override {
        using namespace frontier;
        Vec c=center(s.ms);
        for(int i=0;i<200;i++){
            double u=std::fmod(i*.618+s.ms*.00028,1.);
            double r=160-123*u,a=(i%3)*tau/3+s.ms*.001+u*5.8;
            int k=int(85*u);
            box(dc,int(c.x+r*std::cos(a)),int(c.y+r*std::sin(a)),2,2,RGB(90+k,53+k,165+k));
        }
        for(int layer=0;layer<2;++layer){
            for(int i=0;i<140;++i){
                double a=(layer*.5+i/280.)*tau;
                double r=80+9*std::sin(3*a+s.ms*.003);
                box(dc,int(c.x+r*std::cos(a)),int(c.y+r*.27*std::sin(a)-r*.25*std::cos(a)),4,3,RGB(188,134,255));
            }
            if(!layer){
                disc(dc,c,39,RGB(113,60,207));disc(dc,c,35,RGB(255,202,131));
                disc(dc,c,32,RGB(3,3,14));
            }
        }
        badge(dc,L"引力牵引  /  避开核心",RGB(223,179,255));
    }
};

class FrostStage final:public Stage {
    using Vec=physics::Vec;
public:
    FrostStage():Stage(L"极寒冰环",L"冷却剂泄漏形成两片漂移冰雾，穿过冰环追踪旗舰。",L"冰环内移速减半 · 离开后 0.8 秒回暖，闪避不受影响",36,7,240,5){}
    Kind spawn(int n) const override {return n%5==0?Kind::Elite:n%4==0?Kind::Transport:n%2?Kind::Sniper:Kind::Fighter;}
    static Vec center(int i,int t){
        return {WIDTH*(.5+(i?1:-1)*(.225+.14*std::sin(t*.00065))),
                HEIGHT*(.58+(i?1:-1)*.17*std::cos(t*.00082))};
    }
    static int radius(){return std::clamp(std::min(WIDTH,HEIGHT)/7,76,160);}
    physics::Motion motion(SectorState& s,int dt,Vec p) const override {
        bool inside=false;
        for(int i=0;i<2;++i)if((p-center(i,s.ms)).length()<=radius())inside=true;
        s.thaw=inside?800:std::max(0,s.thaw-dt);
        return {{},1.-s.thaw/1600.};
    }
    void draw(HDC dc,const SectorState& s) const override {
        using namespace frontier;
        int r=radius();
        for(int i=0;i<2;++i){
            Vec c=center(i,s.ms);
            for(int y=-r;y<=r;y+=5){
                int w=int(std::sqrt(r*r-y*y));
                box(dc,int(c.x)-w,int(c.y)+y,2*w,1,RGB(31,92,144));
            }
            for(int j=0;j<180;++j){
                double a=tau*j/180+s.ms*.00032;
                box(dc,int(c.x+r*std::cos(a)),int(c.y+r*std::sin(a)),3,3,j%15<4?RGB(224,255,255):RGB(54,172,232));
                if(j%4==0){
                    double d=r*std::fmod(j*.754+s.ms*.00013,1.);
                    box(dc,int(c.x+d*std::cos(a)),int(c.y+d*std::sin(a)),2,2,RGB(159,234,255));
                }
            }
            for(int k=0;k<6;++k)for(int d=0;d<17;++d){
                double a=k*tau/6;
                box(dc,int(c.x+d*std::cos(a)),int(c.y+d*std::sin(a)),2,2,RGB(178,248,255));
            }
        }
        badge(dc,s.thaw==800?L"冻结中  /  移速 50%":s.thaw?L"回暖中  /  移速 "+std::to_wstring(100-s.thaw/16)+L"%":L"低温预警  /  绕开冰环",RGB(127,230,255));
    }
};

class MeteorStage final:public Stage {
    using Vec=physics::Vec;
public:
    static constexpr int period=4200,warning=1200,travel=2400;
    MeteorStage():Stage(L"陨石风暴",L"外环旗舰藏身于高速碎石流中，突破风暴完成最后一击。",L"橙色虚线预告陨石轨迹 · 每波 3 至 4 枚，穿过空隙",40,8,300,6){}
    Kind spawn(int n) const override {return n%4==0?Kind::Elite:n%5==0?Kind::Bomber:n%3?Kind::Scout:Kind::Tracker;}
    static int count(int wave){return 3+wave%2;}
    // 采用时间参数求位置，预警虚线和实际运动共享同一条抛物线。
    static Vec point(int wave,int lane,double t){
        double sign=wave%2?1.:-1.;
        double start=(lane+.5)/count(wave)-sign*.07;
        double vx=sign*(.29-.02*((wave+lane)%3));
        return {WIDTH*(start+vx*t-sign*.15*t*t),-20+(HEIGHT+40)*(.58*t+.42*t*t)};
    }
    static double progress(int wave,int lane,int age){
        int delay=((wave+lane*2)%3)*240;
        return std::clamp(double(age-delay)/(travel-delay),0.,1.);
    }
    bool update(SectorState& s,int dt,int x,int y) const override {
        int wave=s.ms/period,age=s.ms%period-warning;
        if(s.wave!=wave){s.wave=wave;s.impacts=0;}
        if(age<0 || age-dt>travel)return false;
        bool hit=false;
        for(int i=0;i<count(wave);++i){
            if(s.impacts&(1<<i))continue;
            Vec a=point(wave,i,progress(wave,i,age-dt));
            Vec b=point(wave,i,progress(wave,i,age));
            if(physics::sweptHit(a,b,{double(x),double(y)},30)){
                s.impacts|=1<<i;hit=true;
            }
        }
        return hit;
    }
    void draw(HDC dc,const SectorState& s) const override {
        using namespace frontier;
        int wave=s.ms/period,age=s.ms%period-warning;
        if(age>travel)return;
        for(int i=0;i<count(wave);++i){
            if(s.impacts&(1<<i))continue;
            if(age<0){
                for(int j=0;j<64;++j){
                    Vec p=point(wave,i,j/64.);
                    box(dc,int(p.x)-2,int(p.y),5,7,RGB(255,156,78));
                }
                continue;
            }
            double t=progress(wave,i,age);
            for(int k=13;k>=1;--k){
                Vec p=point(wave,i,t-.007*k);
                int r=14-k;
                box(dc,int(p.x)-r,int(p.y)-3,2*r,7,RGB(255-12*k,140-8*k,48));
            }
            Vec p=point(wave,i,t);
            disc(dc,p,17,RGB(255,203,87));disc(dc,p,14,RGB(158,71,39));
            disc(dc,p+Vec{-5,-5},5,RGB(88,42,45));disc(dc,p+Vec{5,4},4,RGB(86,37,39));
        }
        badge(dc,age<0?L"风暴预警  /  避开虚线":L"陨石来袭  /  注意加速",RGB(255,181,91));
    }
};
