#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    tech::load(L"assets\\tech.cfg");
    assert(!tech::fallback);
    tech::rules=tech::defaults; // 允许玩家自行调价，后续测试使用固定参数
    tech::Rules custom{};
    std::string rows="life 2 10 10 1 - 0\nspeed 5 10 10 4 - 0\ncritical 5 20 20 3 attack 2\nskill 3 10 20 2 life 1\n";
    std::istringstream good(rows+"attack 3 55 60 2 - 0\n");
    assert(tech::parse(good,custom) && custom[0].price(1)==115);
    for(auto s:{"","attack 1 1 1 1 - 0","attack 3 1 1 1 skill 1","attack 3 1 1 1 - 0 extra","attack 3 -1 1 1 - 0","attack 3 1 1 1 - 0\nattack 3 1 1 1 - 0"}){
        std::istringstream bad(rows+s);
        assert(!tech::parse(bad,custom) && custom[0].price(1)==115);
    }
    wchar_t dir[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,dir) && GetTempFileNameW(dir,L"pg9",0,file));
    FILE* f=_wfopen(file,L"w");assert(f);
    fputs("PlaneGame2 200 1 0\n1 2 0 0 0 0 1 0 1 3 1 0 0 0",f);fclose(f);
    tech::load(file);assert(tech::fallback);
    career.load(file);
    assert(!career.error() && career.get().stars[0]==3 && career.get().research[0]==0);
    assert(career.research(3)==Purchase::Locked);
    onKey('K');assert(scene==Scene::Tech);
    onKey(VK_RETURN);onKey(VK_ESCAPE);assert(!confirming && career.get().gold==200);
    onKey(VK_RETURN);onKey(VK_RETURN);
    career.load(file);
    assert(career.get().gold==40 && career.get().research[0]==1 && career.get().rank[1]==2);
    assert(career.research(3)==Purchase::Poor);
    career.earn(30000);
    for(int i=0;i<5;++i){
        while(career.get().research[i]<tech::rules[i].maximum)assert(career.research(i)==Purchase::Success);
        assert(career.research(i)==Purchase::Maxed);
    }
    career.load(file);
    onKey(VK_ESCAPE);onKey(VK_RETURN);onKey('K');onKey(VK_ESCAPE);
    assert(scene==Scene::Hangar);
    onKey(VK_RETURN);
    for(int run=0;run<3;++run){
        assert(player.bulletPower()==5 && player.critChance()==20 && player.lifeCount()==7);
        assert(player.skillBar()[0]->cooldownMs==2400 && player.skillBar()[2]->durationMs==6000);
        restart(run==0);
    }
    player.addLife();player.addLife();assert(player.lifeCount()==8 && player.maxLives()==8);
    player.learn(Perk::Critical);assert(player.critChance()==40);
    for(int i=0;i<5;++i){
        Player base,fast;
        fast.applyCareer(1,{},career.get().research);
        base.selectWeapon('1'+i);fast.selectWeapon('1'+i);
        std::vector<Bullet> a,b;
        for(int t=0;t<1400;++t){base.fire(a);fast.fire(b);}
        assert(b.size()>a.size());
        if(i==0)assert(a.size()==100 && b.size()==130);
    }
    Progress broken;
    broken.load(std::wstring(file)+L"\\bad");
    assert(broken.research(0)==Purchase::LockedSave && broken.get().gold==200 && !broken.get().research[0]);
    DeleteFileW(file);
    puts("V2.9 config, migration, purchases, stats and five weapon rates passed");
}
