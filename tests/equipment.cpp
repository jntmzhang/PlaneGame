#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    using namespace gear;
    std::mt19937 rng(340);
    Inventory sim;
    int grade[Grades]{},found=0;
    for(int i=0;i<100000;++i){
        sim.items.clear();
        if(sim.rollBoss(rng)>0){
            auto& p=sim.items.front();
            assert(p.valid() && sim.valid());
            ++grade[p.grade];++found;
        }
    }
    printf("100000 bosses: %d drops",found);
    assert(abs(found-70000)<1000);
    for(int i=0;i<Grades;++i){
        printf(" %d",grade[i]);
        assert(abs(grade[i]-found*weights[i]/100)<650);
    }
    puts("");
    Inventory kit;
    kit.items={{1,0,3,false,{1,17,0,4,0}},
               {2,3,1,false,{0,0,0,0,2}},
               {3,4,2,false,{0,0,6,0,1}}};
    kit.nextId=4;kit.equipped={1,0,0,2,3};assert(kit.valid());
    Player pilot;pilot.equip(kit);assert(pilot.bulletPower()==4);
    std::vector<Bullet> shots;
    for(int i=0;i<1400;++i)pilot.fire(shots);
    assert(shots.size()==117);
    int x=pilot.posX(),y=pilot.posY()-25;
    assert(shots[0].hit(x,y,10,10,6)==4 && shots[1].hit(x,y,10,10,0)==8);
    pilot.selectWeapon('4');assert(pilot.bulletPower()==2);
    pilot.fire(shots);assert(shots.back().hit(x,y,10,10,7)==4);
    pilot.selectWeapon('5');assert(pilot.critChance()==6);
    pilot.learn(Perk::Pierce);pilot.fire(shots);
    for(int i=1;i<=5;i++)assert(shots.back().hit(x,y,10,10,i)>0);
    assert(shots.back().expired());
    pilot.selectWeapon('2');assert(pilot.bulletPower()==1 && !pilot.critChance());

    wchar_t root[MAX_PATH],path[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg4",0,path));
    FILE* f=_wfopen(path,L"w");assert(f);
    fputs("PlaneGame6 470 1 0\n1 0 0 0 0 0 0 0 0 3 2 0 0 0 0 0 0 1 0 0 0 0 1 0 0 0 0 -1 567 2 0 1 0 0 0 0 0 0",f);
    fclose(f);
    career.load(path);career.seedLoot(3412);
    auto& p=career.get();auto& inv=p.inventory;
    assert(!career.error() && inv.items.empty() && p.gold==470 && p.book.kills==567 && p.stars[1]==2);
    onKey('I');onKey(VK_DELETE);onKey(VK_RETURN);onKey(VK_ESCAPE);assert(scene==Scene::Menu);
    for(int i=0;i<90;++i)career.earn(0,GameEvent{EventType::BossDown});
    auto saved=inv;career.load(path);
    assert(!career.error() && inv.items.size()>30 && saved.items.size()==inv.items.size());
    for(auto& item:saved.items)assert(inv.find(item.id)->rolls==item.rolls);
    onKey('I');int id=warehouse.selectedId(),type=inv.find(id)->type;
    onKey(VK_RETURN);onKey(VK_DELETE);
    assert(!warehouse.confirmId && inv.equipped[type]==id);
    onKey('L');onKey(VK_TAB);assert(warehouse.selectedId()==id);
    int other=0;
    for(auto& item:inv.items)if(item.type==type && item.id!=id){other=item.id;break;}
    assert(other && career.changeGear(other,Action::Equip)==Result::Ok);
    onKey(VK_DELETE);assert(!warehouse.confirmId);
    career.load(path);assert(inv.equipped[type]==other && inv.find(id)->locked);
    onKey('L');onKey(VK_DELETE);assert(warehouse.confirmId==id);
    onKey(VK_ESCAPE);assert(inv.find(id) && !warehouse.confirmId);
    HANDLE locked=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    assert(locked!=INVALID_HANDLE_VALUE);
    onKey(VK_DELETE);onKey(VK_RETURN);
    assert(career.error() && inv.find(id) && p.gold==470);
    CloseHandle(locked);
    int value=prices[inv.find(id)->grade];
    onKey(VK_DELETE);onKey(VK_RETURN);career.load(path);
    assert(!career.error() && !inv.find(id) && p.gold==470+value && inv.equipped[type]==other);
    onKey(VK_ESCAPE);restart();update(3000);onKey('P');onKey('I');update(500);onKey(VK_ESCAPE);
    assert(scene==Scene::Paused);onKey('P');
    bestScore=999999;kills=30;startBoss();update(2000);defeatBoss();update(800);
    auto n=inv.items.size();assert(scene==Scene::Upgrade && !items.empty());
    onKey('I');onKey(VK_ESCAPE);assert(scene==Scene::Upgrade && inv.items.size()==n);
    career.load(path);assert(!career.error() && inv.items.size()==n && p.book.kills==567);
    auto invalid=inv;
    invalid.items[1].id=invalid.items[0].id;assert(!invalid.valid());
    invalid=inv;invalid.equipped[type]=id;assert(!invalid.valid());
    invalid=inv;invalid.items.front().rolls[0]=999;assert(!invalid.valid());
    f=_wfopen(path,L"a");assert(f);fputs("bad",f);fclose(f);
    career.load(path);assert(career.damaged() && !career.save());
    assert(DeleteFileW(path));
    puts("V3.4 gear, old saves, sorting, damage, protection and rollback passed");
}
