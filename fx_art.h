#pragma once
#include "sprite.h"
#include <cmath>
#include <algorithm>

namespace fx {
enum Tint { Fire, Ice, Plasma, Green, Pink, Gold, Count };
inline constexpr COLORREF palette[]={RGB(255,104,33),RGB(42,212,255),RGB(169,89,255),
    RGB(64,248,152),RGB(255,65,125),RGB(255,198,53)};

// 一次创建预乘透明度光晕图集和字体。战斗中复用这些 GDI 资源。
class BrushSet {
    HDC dc=nullptr;
    HBITMAP bitmap=nullptr;
    HGDIOBJ old=nullptr;
public:
    HFONT digits[2]{};
    BrushSet(){
        for(int i=0;i<2;++i)
            digits[i]=CreateFontW(i?-28:-20,0,0,0,FW_HEAVY,i,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Arial");
        dc=CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        auto& header=info.bmiHeader;
        header.biSize=sizeof(header);header.biWidth=64*Count;header.biHeight=-64;
        header.biPlanes=1;header.biBitCount=32;
        void* bits=nullptr;
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!dc || !bitmap)return;
        old=SelectObject(dc,bitmap);
        auto pixels=static_cast<DWORD*>(bits);
        for(int i=0;i<Count;++i)for(int y=0;y<64;++y)for(int x=0;x<64;++x){
            double u=std::max(0.,1-std::hypot(x-31.5,y-31.5)/32);
            DWORD a=DWORD(255*u*u),c=palette[i];
            pixels[y*64*Count+i*64+x]=(a<<24)|((a*GetRValue(c)/255)<<16)|
                ((a*GetGValue(c)/255)<<8)|(a*GetBValue(c)/255);
        }
    }
    ~BrushSet(){
        if(old)SelectObject(dc,old);
        if(bitmap)DeleteObject(bitmap);
        if(dc)DeleteDC(dc);
        for(auto f:digits)if(f)DeleteObject(f);
    }
    void glow(HDC out,int x,int y,int radius,Tint tint,BYTE alpha) const {
        if(old && radius>0)AlphaBlend(out,x-radius,y-radius,2*radius,2*radius,
            dc,64*int(tint),0,64,64,{AC_SRC_OVER,0,alpha,AC_SRC_ALPHA});
    }
};
inline const BrushSet& brushes(){static BrushSet cache;return cache;}
inline void glow(HDC dc,int x,int y,int r,Tint tint,BYTE opacity=220){
    brushes().glow(dc,x,y,r,tint,opacity);
}
inline COLORREF mix(COLORREF a,COLORREF b,double t){
    return RGB(int(GetRValue(a)*(1-t)+GetRValue(b)*t),
               int(GetGValue(a)*(1-t)+GetGValue(b)*t),
               int(GetBValue(a)*(1-t)+GetBValue(b)*t));
}
}
