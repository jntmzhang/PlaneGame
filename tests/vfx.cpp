#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    assert(art::load(L"assets\\"));
    ObjectPool<int,3> pool;
    assert(pool.add(1) && pool.add(2) && pool.add(3) && !pool.add(4));
    int calls=0;
    pool.update([&](int& n){++calls;return n==2;});
    assert(calls==3 && pool.size()==1 && pool[0]==2);
    assert(pool.add(4) && pool.add(5));
    pool.clear();assert(pool.empty() && pool.add(8));
    srand(398);int first=rand();srand(398);
    for(int i=0;i<60;++i)explode(240,200,38);
    assert(fx::particles.size()==1024 && blasts.size()==32 && fx::rings.size()==40);
    assert(rand()==first);
    updateSparks(1100);assert(blasts.empty() && fx::particles.empty() && fx::rings.empty());
    Bullet normal(300,200,7),critical(300,200,14,false,true,Shot::Rail);
    assert(normal.hit(300,200,16,16,1)==7 && !normal.hit(300,200,16,16,1));
    assert(critical.hit(300,200,16,16,1)==14);
    fx::impact(300,200,4,1,false,fx::Ice);
    assert(fx::numbers.size()==2 && fx::numbers[0].amount==11 && fx::numbers[1].crit);
    assert(fx::camera.offset().x==4);
    updateSparks(95);fx::number(300,200,1,1,false);
    assert(fx::numbers.size()==3);
    resizeField(1440,1280);assert(fx::numbers[0].x==514);resizeField(720,640);
    updateSparks(700);assert(fx::numbers.empty() && !fx::camera.offset().x);
    for(int i=0;i<200;++i)fx::number(340,100,1,i,false);
    assert(fx::numbers.size()==96);
    restart();assert(fx::numbers.empty());update(3000);
    fx::camera.kick(4,150);explode(300,200,22);fx::number(300,200,1,1,false);
    onKey('P');update(700);assert(fx::camera.left==150 && !blasts.empty() && !fx::numbers.empty());
    wchar_t root[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"fx3",0,file));
    fx::loadOptions(file);
    onKey('V');selected=4;onKey(VK_RETURN);
    assert(!showEffects && blasts.empty() && !fx::numbers.empty() && fx::camera.left==150);
    selected=5;onKey(VK_RETURN);assert(!showDamage && fx::numbers.empty());
    selected=6;onKey(VK_RETURN);assert(!shakeEnabled && !fx::camera.left);
    showEffects=showDamage=shakeEnabled=true;
    fx::loadOptions(file);assert(!showEffects && !showDamage && !shakeEnabled);
    Bullet rail(130,200,8,false,false,Shot::Rail);
    assert(rail.hit(130,200,12,12)==8 && fx::particles.empty() && fx::numbers.empty() && !fx::camera.left);
    assert(DeleteFileW(file));fx::settingsPath.clear();
    showEffects=showDamage=shakeEnabled=true;
    onKey(VK_ESCAPE);onKey('P');
    bestScore=999999;kills=30;startBoss();update(2000);defeatBoss();
    assert(fx::finale.active && scene==Scene::Upgrade && blasts.size()==1);
    auto elapsed=survivalMs;int px=player.posX(),py=player.posY();
    onKey('1');assert(fx::finale.active && scene==Scene::Upgrade);
    update(380);assert(fx::finale.next==5 && blasts.size()==5 && fx::camera.power==7);
    assert(survivalMs==elapsed && player.posX()==px && player.posY()==py);
    update(420);assert(!fx::finale.active && blasts.empty() && scene==Scene::Upgrade);
    HDC dc=CreateCompatibleDC(nullptr);
    HBITMAP image=CreateBitmap(WIDTH,HEIGHT,1,32,nullptr);
    auto old=SelectObject(dc,image);SetBkMode(dc,TRANSPARENT);
    restart();update(3000);fx::camera.kick(6,200);draw(dc);
    POINT origin;GetViewportOrgEx(dc,&origin);assert(!origin.x && !origin.y);
    assert(GetPixel(dc,1,1)==RGB(8,18,38));
    fx::number(320,200,32,3,true);explode(220,200,40);draw(dc);
    DWORD handles=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<30;++i)draw(dc);
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==handles);
    SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);
    puts("V3.3 pools, damage, settings, pause, boss FX and GDI passed");
}
