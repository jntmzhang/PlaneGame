#pragma once
#include "sprite.h"
#include <vector>
#include <algorithm>
#include <cmath>

// 三层星星共用一个时钟。越亮的星移动越快，取余让它们从顶部重新出现。
inline unsigned long long skyMs = 0;
inline bool scrollStars = true, showEffects = true;

// 半边机身逐行镜像。机翼和喷口的颜色跟随主武器。
inline void fighter(HDC dc,int x,int y,int s,COLORREF accent,int model=0) {
    if(art::fleet.count() || art::falcon.count()){
        for(int side:{-1,1}) {
            art::engine.draw(dc,x+side*3*s-3*s,y+8*s,6*s,6*s);
        }
        if(!art::fleet.draw(dc,x-13*s,y-13*s,26*s,26*s,model))
            art::falcon.draw(dc,x-13*s,y-13*s,26*s,26*s);
        for(int side:{-1,1}) box(dc,x+side*7*s-s,y+4*s,s*2,s,accent);
        return;
    }
    const char* rows[]={
        "1","21","21","221","321","421  5","4421 2","4521 21",
        "4521121","4421231","3312231   5","22322321  2","223523221 2",
        "21352322212","21332322552","12311325551","12233113311","5222311",
        "5311312","1 551 1","  44","  5"
    };
    COLORREF palette[]={0,RGB(45,63,106),RGB(231,246,255),RGB(133,164,204),
                        RGB(37,173,227),accent};
    for(int j=0;j<22;j++) for(int i=0;rows[j][i];i++) {
        if(rows[j][i]==' ') continue;
        for(int side:{-1,1})
            box(dc,x+i*s*side-s/2,y+(j-11)*s,s,s,palette[rows[j][i]-'0']);
    }
    for(int side:{-1,1})
        box(dc,x+side*2*s-s/2,y+11*s,s,s*(1+int(skyMs/90%2)),RGB(117,234,255));
}

inline void background(HDC dc,bool menu=false,int sector=-1) {
    box(dc,0,0,WIDTH,HEIGHT,RGB(4,10,26));
    if(sector<0 || !art::sectors.draw(dc,0,0,WIDTH,HEIGHT,sector,156)) art::orbit.draw(dc,0,0,WIDTH,HEIGHT,0,menu ? 255 : 98);
    const COLORREF colors[] = {RGB(43,64,100), RGB(78,113,157), RGB(153,202,239)};
    for (int i = 0; i < WIDTH * HEIGHT / 2450; i++) {
        unsigned seed = (i+1) * 2654435761u;
        int layer = i % 3;
        int x = (seed >> 8) % WIDTH;
        int y = ((seed ^ (seed >> 16)) + skyMs * (18 << layer) / 1000) % HEIGHT;
        box(dc, x, y, layer == 2 ? 2 : 1, layer+1, colors[layer]);
    }
}

#include "vfx.h"
