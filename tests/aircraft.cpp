#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key


#include <type_traits>
int main(){
    static_assert(std::is_abstract_v<Aircraft>);
    assert(enemyHealth(5)==2 && enemyHealth(6)==3 && enemyHealth(18)==5 && enemyHealth(300)==15);
    auto checkVolley=[](Kind kind,int hp,size_t expected){
        auto e=makeEnemy(kind,3,hp);
        e->setStartY(110);
        Volley shots;
        e->update(1,360,500,16,shots);
        assert(shots.size()==expected);
        e->update(1,360,500,16,shots);
        assert(shots.size()==expected);
    };
    checkVolley(Kind::Fighter,4,2);
    checkVolley(Kind::Fighter,5,3);
    checkVolley(Kind::Elite,5,5);
    checkVolley(Kind::Tracker,5,3);
    onKey(VK_RETURN); assert(scene==Scene::Hangar);
    onKey(VK_LEFT); assert(preview->model==Model::Aurora);
    onKey(VK_ESCAPE); assert(scene==Scene::Menu && !preview);
    career.earn(2000);
    for(int i=1;i<MODEL_COUNT;i++) assert(career.buy(i)==Purchase::Success);
    int hp[]={3,3,4,3,2,2}, speeds[]={6,8,5,6,7,6}, weapons[]={0,1,0,4,2,3};
    for(int i=0;i<MODEL_COUNT;++i){
        scene=Scene::Menu;onKey(VK_RETURN);onKey('1'+i);onKey(VK_RETURN);
        assert(scene==Scene::Countdown && int(player.aircraft().model)==i);
        assert(player.lifeCount()==hp[i] && player.speed(0)==speeds[i]);
        assert(player.speed(99999)==speeds[i]+3 && player.weapons().selected()==weapons[i]);
        auto bar=player.skillBar();
        if(i==0)assert(defense==4);else assert(defense==3);
        if(i==1)assert(bar[0]->cooldownMs==2000);
        if(i==2)assert(bar[2]->durationMs==7000);
        player.fire(bullets);
        if(i==3)assert(bullets.front().hit(player.posX(),player.posY()-25,10,10)==8);
        if(i==4)assert(bullets.size()==3 && !player.learn(Perk::Wing));
        if(i==5){
            assert(bar[0]->cooldownMs==2400 && bar[1]->cooldownMs==16000 &&
                bar[2]->cooldownMs==24000 && bar[3]->cooldownMs==36000);
            assert(bullets[0].hit(360,100,10,10)==2);
            player.cast(VK_SPACE,enemyBullets);player.update(100,0);
            assert(player.beamDamage(360,100,10,10)==6);
        }
        restart(); assert(player.lifeCount()==hp[i] && bar[0]->remaining()==0);
    }
    bestScore=999999;
    player.deploy(Model::Titan);restart();update(3000);onKey('E');
    for(int j=0;j<3;j++){
        enemies[0]=makeEnemy(Kind::Fighter,1,3);
        enemies[0]->setStartY(HEIGHT+25);
        updateEnemy(0,16);
    }
    assert(escaped==3 && defense==3 && breaches==1 && player.lifeCount()==3 && kills==0);
    kills=29;
    newEnemy(1);++enemyCount;
    int survivor=enemyId[1];
    defeatEnemy(0);
    assert(bossActive() && enemyCount==1 && enemyId[0]==survivor);
    update(2000);updateGuards(1499);assert(enemyCount==1);
    onKey('P');update(1000);assert(enemyCount==1 && guardMs==1);onKey('P');
    updateGuards(1);assert(enemyCount==2);
    int id=enemyId[1];defeatEnemy(0);
    assert(guardKills==1 && enemyCount==1 && enemyId[0]==id && kills==30 && score>0);
    enemies[0]=makeEnemy(Kind::Fighter,4,1);
    enemies[0]->setStartY(HEIGHT+25);updateEnemy(0,16);
    assert(defense==2 && !enemyCount && escaped==4);
    updateGuards(2600);assert(enemyCount==1);
    enemies[0]=makeEnemy(Kind::Fighter,4,1);enemies[0]->setStartY(350);
    player.selectWeapon('3');
    for(int i=0;i<35 && guardKills==1;i++)update(16);
    assert(guardKills==2 && kills==30 && scene==Scene::Playing);
    updateGuards(2600);assert(enemyCount==1);
    defeatBoss();
    assert(scene==Scene::Upgrade && defense==3 && enemyCount==MAX_ENEMIES && kills==30);
    onKey(VK_SPACE);onKey('1');assert(scene==Scene::Playing);
    restart();assert(!escaped && !breaches && !guardKills && player.lifeCount()==4);
    // 将致命漏敌的结算成绩写入测试专属临时目录。
    wchar_t root[MAX_PATH],dir[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg6",0,dir));
    assert(DeleteFileW(dir) && CreateDirectoryW(dir,nullptr));
    recordPath=std::wstring(dir)+L"\\highscore.txt";
    update(3000);
    for(int i=0;i<12;i++)enemyEscaped();
    assert(scene==Scene::Result && player.lifeCount()==0 && ranking.size()==1);
    DeleteFileW(rankingPath().c_str());RemoveDirectoryW(dir);
    onKey('G');onKey('1');onKey(VK_RETURN);
    assert(player.capacity()==4 && player.skillBar()[2]->durationMs==5000);
    puts("V2.6 aircraft, hangar, defense and escorts passed");
}
