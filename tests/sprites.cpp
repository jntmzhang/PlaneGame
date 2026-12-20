// 从项目目录运行，直接测试 PNG 解码、动画时间和战斗暂停。
#include "../window.h"
#include <cassert>
bool noInput(int) { return false; }
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    assert(art::load(L"assets\\"));
    assert(art::squadron.count()==7 && art::commanders.count()==3);
    assert(art::burst.count()==10);
    Sprite missing;
    Animation empty(missing,0,true);
    assert(empty.finished() && empty.frame()==-1);
    Animation a(art::burst,40,false), b(art::burst,40,false);
    a.update(39); assert(a.frame()==0);
    a.update(1); assert(a.frame()==1 && b.frame()==0);
    a.update(359); assert(a.frame()==9 && !a.finished());
    a.update(1); assert(a.finished() && a.frame()==-1);
    a.reset(); assert(a.frame()==0);
    Animation loop(art::plume,75,true);
    loop.update(301); assert(loop.frame()==0);
    loop.update(750); assert(loop.frame()==2);
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP bmp=CreateBitmap(128,128,1,32,nullptr);
    auto old=SelectObject(dc,bmp);
    box(dc,0,0,128,128,RGB(1,2,3));
    assert(art::squadron.draw(dc,0,0,128,128,0));
    assert(GetPixel(dc,0,0)==RGB(1,2,3));
    assert(GetPixel(dc,64,64)!=RGB(1,2,3));
    assert(!art::squadron.draw(dc,0,0,128,128,7));
    assert(a.draw(dc,0,0,128,128) && a.frame()==0);
    SelectObject(dc,old); DeleteObject(bmp); DeleteDC(dc);
    restart(); explode(200,200,22);
    update(80); assert(blasts.size()==1 && blasts[0].animation.frame()==2);
    onKey('P'); update(400); assert(blasts.size()==1);
    scene=Scene::Upgrade;update(400);assert(blasts.size()==1);
    scene=Scene::Countdown;update(320);assert(blasts.empty());
    showEffects=false;explode(200,200,22);assert(blasts.empty());
    puts("Sprite and Animation tests passed");
}
