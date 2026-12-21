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
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg8",0,file));
    FILE* f=_wfopen(file,L"w"); assert(f);
    fputs("PlaneGame1 385 1 0\n1 2 0 0 0 0 1 0 0",f);fclose(f);
    career.load(file);
    assert(career.get().gold==385 && career.get().rank[1]==2 && !career.error());
    onKey(VK_DOWN);onKey(VK_RETURN);assert(scene==Scene::Map);
    onKey('2');onKey(VK_RETURN);assert(scene==Scene::Map && !stages.active());
    onKey('1');onKey(VK_RETURN);onKey(VK_RETURN);
    for(int i=0;i<STAGE_COUNT;i++){
        assert(scene==Scene::Countdown && stages.number()==i+1 && kills==0);
        assert(sceneMusic()==Music(int(Music::Sector1)+i));
        update(3000);
        assert(scene==Scene::Playing && enemyCount==stages.current().formation);
        if(i==2){
            update(7800);assert(stages.jammed());
            onKey('P');update(1200);assert(stages.jammed());
            onKey('P');update(1200);assert(!stages.jammed());
        }
        if(i==1)enemyEscaped();
        for(int n=0;n<stages.current().goal;n++)defeatEnemy(0);
        assert(scene==Scene::Warning && boss->rank()==i+1);
        update(2000);boss->takeDamage(99999,false);defeatBoss();
        update(800); // 等待首领爆炸结束后操作通关面板
        assert(scene==Scene::Clear && stages.stars==(i==1?2:3));
        int gold=career.get().gold;
        stages.clear(career,earnings,0);assert(career.get().gold==gold);
        career.load(file);
        assert(career.get().stars[i]==stages.stars && !career.error());
        assert(!bestScore && ranking.empty());
        onKey(VK_RETURN);
        if(i+1<STAGE_COUNT){
            assert(scene==Scene::Upgrade);
            auto perk=offers[0];int lv=player.upgrades().level(perk);
            onKey('1');assert(player.upgrades().level(perk)==lv+1 && items.size()==1 && player.posX()==WIDTH/2);
        }
    }
    assert(scene==Scene::Map);
    onKey('1');onKey(VK_RETURN);onKey(VK_RETURN);stages.losses=1;
    stages.clear(career,earnings,2);assert(stages.stars==1 && career.get().stars[0]==3);
    scene=Scene::Map;onKey(VK_ESCAPE);onKey(VK_RETURN);onKey(VK_RETURN);update(3000);
    assert(!stages.active() && scene==Scene::Playing && sceneMusic()==Music::Flight);
    bestScore=999999; kills=29;defeatEnemy(0);assert(scene==Scene::Warning && boss->rank()==1);
    assert(DeleteFileW(file));
    puts("V3.1 eight sectors, migration and endless passed");
}
