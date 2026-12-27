#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    wchar_t root[MAX_PATH],dir[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg7",0,dir));
    assert(DeleteFileW(dir) && CreateDirectoryW(dir,nullptr));
    auto path=std::wstring(dir)+L"\\progress.txt";
    recordPath=std::wstring(dir)+L"\\highscore.txt";
    career.load(path);
    assert(career.get().gold==200 && career.get().rank[0]==1);
    assert(!career.choose(1,1) && career.buy(5)==Purchase::Poor);
    onKey(VK_RETURN);onKey('2');onKey(VK_RETURN);
    assert(scene==Scene::Shop && product==1);
    onKey(VK_RETURN);onKey(VK_ESCAPE);assert(!confirming && career.get().gold==200);
    onKey(VK_RETURN);onKey(VK_RETURN);assert(career.get().gold==50);
    onKey(VK_ESCAPE);onKey(VK_DOWN);onKey(VK_RETURN);
    assert(scene==Scene::Countdown && mode().coins==150);
    update(3000);defeatEnemy(0);assert(earnings.total==6 && career.get().gold==56);
    kills=30;startBoss();assert(boss->maximum()==200);
    defeatBoss();assert(earnings.total==126);onKey(VK_SPACE);
    onKey('1');finishGame();finishGame();
    assert(earnings.total==246 && earnings.bonus==120 && ranking.size()==1);
    career.load(path);
    assert(career.get().gold==296 && career.get().rank[1]==1 && career.get().last==1 && career.get().mode==2);
    career.earn(5000);
    for(int i=0;i<4;i++)assert(career.buy(1)==Purchase::Success);
    assert(career.buy(1)==Purchase::Maxed && career.get().rank[0]==1);
    for(int i=6;i<=8;i++)assert(career.buy(i)==Purchase::Success);
    career.load(path);
    for(int i=0;i<2;i++){
        restart();assert(player.lifeCount()==4 && player.fireRate()==2 && player.shotDamage()==2);
        assert(player.skillBar()[0]->cooldownMs==1600 && earnings.total==0);
    }
    for(int i=0;i<MODE_COUNT;i++){
        assert(career.choose(1,i));restart();
        assert(enemySpeed()==2*modes[i].speed/100.);
        earnings.add(career,100);assert(earnings.total==modes[i].coins);
    }
    career.load(path);
    assert(!career.damaged() && mode().inferno && enemyCount==3);
    assert(!career.choose(1,MODE_COUNT));
    Enemy fighter(3,4);
    fighter.setStartY(179);
    Volley fire;
    fighter.update(1,360,500,16,fire,true);
    assert(fire.size()==5);
    fighter.update(1,360,500,16,fire,true);
    assert(fire.size()==5);
    update(3000);kills=29;defeatEnemy(0);
    assert(enemyCount==2 && boss->maximum()==320);
    update(2000);updateGuards(800);updateGuards(950);updateGuards(950);
    assert(enemyCount==4 && kills==30);
    defeatEnemy(1);updateGuards(950);
    assert(enemyCount==4 && guardKills==1 && kills==30);
    Progress broken;
    broken.load(path+L"\\bad");
    assert(broken.buy(1)==Purchase::LockedSave && broken.get().gold==200 && !broken.get().rank[1]);
    FILE* f=_wfopen(path.c_str(),L"w");assert(f);fputs("broken",f);fclose(f);
    broken.load(path);assert(broken.damaged() && !broken.save());
    DeleteFileW(path.c_str());DeleteFileW(recordPath.c_str());DeleteFileW(rankingPath().c_str());
    RemoveDirectoryW(dir);
    puts("V2.7 progress passed");
}
