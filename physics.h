#pragma once
#include <algorithm>
#include <cmath>

namespace physics {
struct Vec {
    double x=0,y=0;
    Vec operator+(Vec b) const {return {x+b.x,y+b.y};}
    Vec operator-(Vec b) const {return {x-b.x,y-b.y};}
    Vec operator*(double k) const {return {x*k,y*k};}
    double dot(Vec b) const {return x*b.x+y*b.y;}
    double length() const {return std::hypot(x,y);}
    Vec capped(double maximum) const {
        double n=length();
        return n>maximum?*this*(maximum/n):*this;
    }
};
// 软化的反平方引力。中心处向量为零，不会除零。
inline Vec gravity(Vec displacement){
    double r2=displacement.dot(displacement)+80.*80;
    return displacement*(12000000./(r2*std::sqrt(r2)));
}
struct Motion {
    Vec drift;
    double control=1;
};
// 将小数像素留给下一帧，避免微弱引力和半速移动被整数截断。
inline int pixels(double delta,double& remainder){
    double total=delta+remainder;
    int whole=int(std::round(total));
    remainder=total-whole;
    return whole;
}
inline bool sweptHit(Vec a,Vec b,Vec point,double radius){
    Vec path=b-a;
    double len2=path.dot(path);
    double t=len2>0?std::clamp((point-a).dot(path)/len2,0.,1.):0.;
    return (a+path*t-point).length()<=radius;
}
}
