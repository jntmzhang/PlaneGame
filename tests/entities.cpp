// 从 PlaneGame 目录单独编译此文件。它不启动窗口，也不会写入排行榜。
#include "../item.h"
#include "../boss.h"
#include <cassert>
#include <cstdio>

void testPlayerAndItems() {
    Player p;
    Volley incoming;
    assert(p.lifeCount() == 3 && p.speed(6000) == 9);
    assert(p.takeHit() && !p.takeHit() && p.lifeCount() == 2);
    p.reset();
    assert(p.cast('E',incoming) && !p.takeHit());
    assert(!p.cast('E',incoming));
    p.update(5000,0);
    assert(p.takeHit());

    Item life(p.posX(),p.posY(),Item::Type::Life);
    life.update(p);
    life.update(p);
    assert(life.expired() && p.lifeCount()==3);
    for (int i=0; i<12; i++) {
        p.addLife(); p.addShot(); p.addDamage(); p.addRate();
    }
    assert(p.lifeCount()==5 && p.shotCount()==5 && p.shotDamage()==5 && p.fireRate()==6);
    std::vector<Item> drops;
    Item::drop(drops,30,30,p,true);
    assert(drops.size()==1 && drops.front().kind()==Item::Type::Shield);
    p.reset();
    assert(p.shotCount()==1 && p.cast('E',incoming));
}

void testBullets() {
    Player p;
    std::vector<Bullet> shots;
    p.fire(shots);
    p.addDamage();  // 已发射的子弹保留原来的伤害
    assert(shots.size()==1);
    auto& b = shots.front();
    assert(b.hit(0,0,1,1)==0);
    assert(b.hit(p.posX(),p.posY()-25,1,1)==1);
    assert(b.expired() && b.hit(p.posX(),p.posY()-25,1,1)==0);

    for (int distance : {64,65}) {
        EnemyBullet bomb(100,100,0,2);
        bomb.armBomb(2);
        assert(!bomb.update(100+distance,104));
        assert(bomb.update(100+distance,104)==(distance==64));
        assert(bomb.expired());
    }
    Volley incoming;
    incoming.emplace_back(100,100,0);
    assert(p.cast('Q',incoming) && incoming.empty());
}

void testBoss() {
    FlameBoss boss(1);
    Volley incoming;
    assert(boss.active() && boss.health()==120);
    for (int i=0;i<70;i++) boss.update(16,100,500,incoming);
    assert(incoming.size()==5 && boss.currentPhase()==Boss::Phase::Rest);
    for (int i=0;i<72;i++) boss.update(16,100,500,incoming);
    assert(boss.currentPhase()==Boss::Phase::Warning && !boss.threatens(100,500));
    for (int i=0;i<60;i++) boss.update(16,300,500,incoming);
    assert(boss.threatens(100,500) && !boss.threatens(300,500));
    assert(!boss.takeDamage(119,true) && boss.health()==1);
    assert(boss.takeDamage(4,true) && !boss.active() && boss.health()==0);
    assert(!boss.takeDamage(4,true));
    ThunderBoss second(2);
    assert(second.health()==200 && second.points()==2000);
}

int main() {
    testPlayerAndItems();
    testBullets();
    testBoss();
    puts("V2.0 entity tests passed");
}
