#pragma once
#include "window.h"
#include <objidl.h>
#include <gdiplus.h>
#include <cstring>
#include <algorithm>

// 一张透明 PNG，可包含横向等宽的多帧。只保存像素，不保存播放时间。
class Sprite {
    HDC source=nullptr;
    HBITMAP bitmap=nullptr;
    HGDIOBJ previous=nullptr;
    int frameWidth=0, height=0, frames=0;
    void release() {
        if(previous) SelectObject(source,previous);
        if(bitmap) DeleteObject(bitmap);
        if(source) DeleteDC(source);
        source=nullptr; bitmap=nullptr; previous=nullptr;
        frameWidth=height=frames=0;
    }
public:
    Sprite()=default;
    Sprite(const Sprite&)=delete;
    Sprite& operator=(const Sprite&)=delete;
    ~Sprite(){ release(); }
    int count() const { return frames; }

    bool load(const std::wstring& path,int columns=1,bool white=false) {
        Gdiplus::Bitmap png(path.c_str());
        int w=png.GetWidth(), h=png.GetHeight();
        if(columns<1 || w<=0 || h<=0 || w%columns || w>16384 || h>16384) return false;
        BITMAPINFO info={};
        auto& header=info.bmiHeader;
        header.biSize=sizeof(header);
        header.biWidth=w;
        header.biHeight=-h; // PNG 和内存位图都从最上方开始
        header.biPlanes=1;
        header.biBitCount=32;
        void* pixels=nullptr;
        HBITMAP next=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(!next) return false;
        Gdiplus::Rect rect(0,0,w,h);
        Gdiplus::BitmapData data{};
        // AlphaBlend 要求颜色已经乘过透明度。
        if(png.LockBits(&rect,Gdiplus::ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Gdiplus::Ok) {
            DeleteObject(next);
            return false;
        }
        for(int row=0;row<h;row++)
            std::memcpy(static_cast<BYTE*>(pixels)+row*w*4,
                        static_cast<BYTE*>(data.Scan0)+row*data.Stride,w*4);
        png.UnlockBits(&data);
        if(white) {
            auto* p=static_cast<DWORD*>(pixels);
            for(int i=0;i<w*h;i++) p[i]=(p[i]>>24)*0x01010101u;
        }
        HDC dc=CreateCompatibleDC(nullptr);
        HGDIOBJ old=dc ? SelectObject(dc,next) : nullptr;
        if(!old) {
            if(dc) DeleteDC(dc);
            DeleteObject(next);
            return false;
        }
        release();
        source=dc; bitmap=next; previous=old;
        frameWidth=w/columns; height=h; frames=columns;
        return true;
    }
    bool draw(HDC dc,int x,int y,int w,int h,int frame=0,BYTE alpha=255) const {
        if(frame<0 || frame>=frames || w<=0 || h<=0) return false;
        BLENDFUNCTION blend={AC_SRC_OVER,0,alpha,AC_SRC_ALPHA};
        return AlphaBlend(dc,x,y,w,h,source,frame*frameWidth,0,frameWidth,height,blend)!=0;
    }
};

// 每个实例只有自己的播放进度。即使卡顿跨过多帧，仍然按实际时间播放。
class Animation {
    const Sprite* sheet;
    int frameMs;
    bool looping;
    unsigned long long elapsed=0;
public:
    Animation(const Sprite& sprite,int ms,bool loop)
        :sheet(&sprite),frameMs(std::max(1,ms)),looping(loop) {}
    void update(unsigned ms) { elapsed+=ms; }
    void reset() { elapsed=0; }
    bool finished() const { return !sheet->count() || (!looping && elapsed/frameMs>=unsigned(sheet->count())); }
    int frame() const { return finished() ? -1 : int(elapsed/frameMs%sheet->count()); }
    bool draw(HDC dc,int x,int y,int w,int h,BYTE opacity=255) const {
        return sheet->draw(dc,x,y,w,h,frame(),opacity);
    }
};

// 在 main 入口初始化一次。所有 Sprite 都比引用它们的动画活得久。
namespace art {
inline Sprite sectors,hitEnemy,hitBoss,fleet,falcon, launch, squadron, commanders, burst, plume, barrier, icons, bolts, beams, orbit;
inline Animation engine(plume,75,true), shield(barrier,75,true);
inline std::wstring folder() {
    wchar_t path[MAX_PATH]={};
    GetModuleFileNameW(nullptr,path,MAX_PATH);
    std::wstring exe=path;
    return exe.substr(0,exe.find_last_of(L"\\")+1)+L"assets\\";
}
inline bool load(const std::wstring& dir=folder()) {
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return false;
    bool ok=true;
    ok &= fleet.load(dir+L"fleet.png",6);
    ok &= falcon.load(dir+L"falcon.png");
    ok &= launch.load(dir+L"launch.png");
    ok &= squadron.load(dir+L"squadron.png",7);
    ok &= commanders.load(dir+L"commanders.png",3);
    ok &= hitEnemy.load(dir+L"squadron.png",7,true);
    ok &= hitBoss.load(dir+L"commanders.png",3,true);
    ok &= burst.load(dir+L"burst.png",10);
    ok &= plume.load(dir+L"plume.png",4);
    ok &= barrier.load(dir+L"barrier.png",6);
    ok &= icons.load(dir+L"icons.png",9);
    ok &= bolts.load(dir+L"bolts.png",7);
    ok &= beams.load(dir+L"beams.png",2);
    ok &= sectors.load(dir+L"sectors.png",8);
    ok &= orbit.load(dir+L"orbit.png");
    Gdiplus::GdiplusShutdown(token); // 此时只保留 GDI 位图
    return ok;
}
}
