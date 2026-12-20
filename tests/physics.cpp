#include "../window.h"
#include <cassert>
bool movingRight=false;
bool drive(int k){return movingRight && k==VK_RIGHT;}
#define key drive
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    using namespace physics;
    assert(gravity({}).length()==0);
    assert(gravity({80,0}).x>gravity({240,0}).x && gravity({-80,0}).x<0);
    GravityStage gravityMap;
    SectorState s;
    Vec pilot{100,300};
    for(int i=0;i<100;++i){
        s.ms+=16;
        auto m=gravityMap.motion(s,16,pilot);
        assert(s.velocity.length()<=125.000001 && m.drift.x>0);
    }
    Vec core=GravityStage::center(s.ms);
    assert(gravityMap.update(s,16,int(core.x),int(core.y)));
    assert(!gravityMap.update(s,16,10,10));
    assert(gravityMap.motion(s,5000,pilot).drift.length()<=12.50001);

    FrostStage ice;
    s={};
    auto frozen=ice.motion(s,16,FrostStage::center(0,0));
    assert(frozen.control==.5);
    Player ship;
    movingRight=true;
    int x=ship.posX();
    ship.update(16,2000,frozen);ship.update(16,2000,frozen);
    assert(ship.posX()==x+7);
    assert(ice.motion(s,400,{0,0}).control==.75);
    assert(ice.motion(s,400,{0,0}).control==1);
    movingRight=false;
    assert(sweptHit({0,5},{150,5},{70,10},6));
    assert(!sweptHit({0,5},{150,5},{160,5},6));
    assert(sweptHit({3,5},{3,5},{3,5},1));
    MeteorStage storm;
    s={};s.ms=1199;
    assert(!storm.update(s,16,WIDTH/2,100));
    auto p=storm.point(0,0,.5);
    s.ms=2800;
    assert(storm.update(s,800,int(p.x),int(p.y)));
    assert(!storm.update(s,800,int(p.x),int(p.y)));
    s.ms=4200;assert(!storm.update(s,16,0,0) && s.impacts==0 && s.wave==1);
    assert(storm.count(0)==3 && storm.count(1)==4);
    assert(storm.progress(0,0,240)>0 && storm.progress(0,1,240)==0);

    wchar_t root[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg1",0,file));
    FILE* f=_wfopen(file,L"w");assert(f);
    fputs("PlaneGame4 421 1 0\n1 2 0 0 0 0 1 0 1 3 2 1 3 1 2 1 0 0 0 3 1 0 2 0 3",f);fclose(f);
    career.load(file);
    auto& profile=career.get();
    assert(!career.error() && profile.gold==421 && profile.stars[4]==1 && !profile.stars[5]);
    assert(profile.research[0]==2 && profile.fleet.slots[1]==3 && profile.fleet.levels[0]==3);
    scene=Scene::Map;onKey('8');onKey(VK_RETURN);assert(scene==Scene::Map);
    onKey('2');onKey(VK_DOWN);assert(stages.selection==5);
    onKey(VK_RETURN);onKey(VK_RETURN);update(3000);assert(stages.number()==6);
    int start=player.posY();for(int i=0;i<16;i++)update(16);
    assert(player.posY()<start);
    onKey('P');int paused=player.posY();update(2000);assert(player.posY()==paused);
    stages.clear(career,earnings,0);career.load(file);
    assert(profile.stars[5]==3 && profile.fleet.slots[1]==3 && profile.research[0]==2);
    assert(stages.start(6,profile));
    assert(stages.advance(16,0,0).drift.length()==0);
    stages.endless();assert(stages.advance(500,0,0).control==1 && !stages.collide(500,0,0));
    assert(DeleteFileW(file));
    puts("V3.1 physics and PlaneGame4 migration passed");
}
