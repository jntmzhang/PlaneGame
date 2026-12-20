#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    wchar_t root[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg0",0,file));
    FILE* f=_wfopen(file,L"w");assert(f);
    fputs("PlaneGame3 200 1 0\n1 2 0 0 0 0 1 0 1 3 1 0 0 0 2 1 0 0 0",f);fclose(f);
    career.load(file);
    const auto& p=career.get();
    assert(!career.error() && p.gold==200 && p.fleet.slots[0]==-1 && p.research[0]==2);
    onKey('V');assert(scene==Scene::Drones);
    onKey(VK_RETURN);onKey(VK_ESCAPE);assert(!confirming && p.gold==200);
    onKey(VK_RETURN);onKey(VK_RETURN);assert(p.gold==40 && p.fleet.slots[0]==0);
    assert(career.changeDrone(2,true)==Purchase::Poor && career.changeDrone(1,false)==Purchase::Locked);
    career.earn(20000);
    for(int i=0;i<4;++i){
        while(p.fleet.levels[i]<5)assert(career.changeDrone(i,true)==Purchase::Success);
        assert(career.changeDrone(i,true)==Purchase::Maxed);
    }
    assert(p.fleet.slots[1]==1 && career.changeDrone(2,false)==Purchase::Locked);
    onKey('2');onKey(VK_SPACE);onKey('4');onKey(VK_SPACE);
    career.load(file);
    assert(p.fleet.slots[0]==0 && p.fleet.slots[1]==3 && p.fleet.levels[3]==5 && p.stars[0]==3);
    auto invalid=p;invalid.fleet.slots[1]=0;assert(!invalid.valid());
    invalid.fleet.slots[1]=5;assert(!invalid.valid());
    onKey(VK_ESCAPE);onKey(VK_RETURN);onKey('V');onKey(VK_ESCAPE);
    assert(scene==Scene::Hangar);onKey(VK_RETURN);update(3000);update(16);
    assert(squad.active() && bullets.size()==3);
    onKey('P');update(6000);assert(scene==Scene::Paused && bullets.size()==3);
    onKey('P');update(16);assert(bullets.size()==3);
    restart(true);update(3000);update(16);assert(bullets.empty()); // 连战保留主武器装填及双机冷却
    for(int i=0;i<12;++i)update(16);
    assert(bullets.size()==1); // 机枪先恢复，赤隼仍未到 340 ms
    for(int i=0;i<8;++i)update(16);
    assert(bullets.size()==2); // 赤隼恢复，紫电仍在装填
    restart();update(3000);update(16);assert(bullets.size()==3);
    auto a=escort::orbit(350,300,0),b=escort::orbit(350,300,escort::pi);
    assert(a.x==418 && b.x==282 && a.y==300 && b.y==300);
    assert(escort::orbit(350,300,escort::pi/2).y==346);
    Targets ts{{350,-10,3},{333,299,2},{360,300,1}};
    assert(droneTarget(ts,350,300)->id==1);
    ts.push_back({50,60,0});assert(droneTarget(ts,350,300)->id==0);
    ts.clear();assert(!droneTarget(ts,350,300));
    Player pilot;
    std::vector<Bullet> out;
    Volley incoming;
    escort::Frame frame{1,pilot,ts,out,incoming,false};
    squad.deploy(p.fleet);squad.update(frame);assert(out.empty());
    frame.jammed=true;ts.push_back({300,400,6});squad.update(frame);assert(out.empty());
    frame.jammed=false;squad.update(frame);assert(out.size()==2);
    for(int i=0;i<4;++i)out[1].update(ts);
    ts={{500,520,7}};
    for(int i=0;i<50;++i)out[1].update(ts);
    assert(out[1].hit(500,520,10,10,7)==8);
    escort::Loadout support{{0,5,5,0},{1,2}};
    squad.deploy(support);
    incoming.emplace_back(pilot.posX(),pilot.posY()-50,0);
    incoming.emplace_back(pilot.posX(),pilot.posY()-60,0);
    squad.update(frame);assert(incoming[0].expired() && !incoming[1].expired());
    frame.ms=999;squad.update(frame);assert(!incoming[1].expired());
    frame.ms=1;squad.update(frame);assert(incoming[1].expired());
    frame.ms=14999;squad.update(frame);assert(pilot.lifeCount()==4);
    pilot.addLife();frame.ms=16000;squad.update(frame);assert(pilot.lifeCount()==5);
    pilot.breach();frame.ms=1;squad.update(frame);assert(pilot.lifeCount()==5);
    Progress broken;broken.load(std::wstring(file)+L"\\bad");
    assert(broken.changeDrone(0,true)==Purchase::LockedSave && broken.get().gold==200 && !broken.get().fleet.levels[0]);
    DeleteFileW(file);
    puts("V3.0 saves, two slots, orbit, boss focus, retargeting, support and cooldowns passed");
}
