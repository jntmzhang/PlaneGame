// g++ -std=c++17 tests/bosses.cpp -o test-bosses.exe -lgdi32 -static
#include "../window.h"
#include <cassert>
bool noInput(int) { return false; }
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

void testThresholds(int level) {
    auto b = makeBoss(level);
    int max = b->maximum();
    assert(max==160+(level-1)*110);
    Volley out;
    for(int i=0;i<70;i++) b->update(16,100,500,out);
    assert(b->currentPhase()==Boss::Phase::Rest);
    while (b->currentPhase()==Boss::Phase::Rest) b->update(16,100,500,out);
    assert(b->currentPhase()==Boss::Phase::Warning);
    b->takeDamage(max*4/10-1,false);
    assert(b->currentStage()==Boss::Stage::Normal);
    b->takeDamage(1,false);
    assert(b->currentStage()==Boss::Stage::Enhanced && b->currentPhase()==Boss::Phase::Prepare);
    b->takeDamage(max*3/10-1,false);
    assert(b->currentStage()==Boss::Stage::Enhanced);
    b->takeDamage(1,false);
    assert(b->currentStage()==Boss::Stage::Frenzy);
    assert(b->takeDamage(max,false) && !b->takeDamage(1,false));
    b=makeBoss(level);
    b->takeDamage(max-1,false);
    assert(b->currentStage()==Boss::Stage::Frenzy);
}

void testAttacks() {
    for(int level=1;level<=3;level++) for(int stage=1;stage<=3;stage++) {
        previewBoss(level,stage);
        assert(int(boss->currentStage())==stage);
        int i=0;
        while (boss->currentPhase()==Boss::Phase::Prepare && i++<100)
            boss->update(16,100,500,enemyBullets);
        assert(i==(stage==1 ? 70:45));
        if(level==1) assert(int(enemyBullets.size())==5+2*stage);
        if(level==2) assert(int(enemyBullets.size())==stage+2+(stage>=2));
        if(level==3) {
            auto h=dynamic_cast<HiveBoss*>(boss.get());
            assert(h && h->droneCount()==stage+1);
            std::vector<Bullet> bullets;
            bullets.emplace_back(h->posX()-stage*20,h->posY()+32,20);
            h->intercept(bullets,player);
            assert(h->droneCount()==stage && bullets[0].expired());
        }
        for(i=0;i<200 && boss->currentPhase()!=Boss::Phase::Warning;i++)
            boss->update(16,100,500,enemyBullets);
        assert(boss->currentPhase()==Boss::Phase::Warning);
        int bombs=0;
        for(i=0;i<100 && boss->currentPhase()==Boss::Phase::Warning;i++){
            int n=int(enemyBullets.size());
            boss->update(16,600,500,enemyBullets);
            bombs=int(enemyBullets.size())-n;
        }
        assert(boss->currentPhase()==Boss::Phase::Strike);
        if(level==3) assert(bombs==stage);
        else {
            assert(boss->threatens(100,500) && !boss->threatens(600,500));
            assert(boss->threatens(100,300)==(level==1));
            assert(boss->threatens(235,500)==(stage>=2));
            assert(boss->threatens(370,500)==(stage==3));
        }
        for(i=0;i<20;i++) boss->update(16,600,500,enemyBullets);
        assert(boss->currentPhase()==Boss::Phase::Prepare);
    }
}

int main(){
    for(int i=1;i<=12;i++){
        testThresholds(i);
        assert(makeBoss(i)->name()==makeBoss((i-1)%3+1)->name());
    }
    testAttacks();
    onKey('B');
    for(int i=1;i<=3;i++){
        for(int j=1;j<=3;j++){
            onKey('0'+j);
            assert(boss->rank()==i && int(boss->currentStage())==j);
            for(int t=0;t<400;t++){
                if(t==100) resizeField(1440,960);
                if(t==200) resizeField(720,640);
                update(16);
            }
        }
        onKey(VK_RIGHT);
    }
    onKey(VK_ESCAPE);
    assert(scene==Scene::Menu && !boss && !score && !kills && player.lifeCount()==3);
    puts("V2.2 boss tests passed");
}
