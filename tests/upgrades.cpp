// 单独编译这个测试入口。使用固定随机种子，不写入玩家的存档。
#include "../window.h"
#include <cassert>
bool noInput(int) { return false; }
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

void testOffers() {
    std::mt19937 rng(123);
    for (int run=0; run<100; run++) {
        Upgrades u;
        for (int round=0; round<100; round++) {
            auto cards = drawOffers(u,rng);
            assert(cards[0]!=cards[1] && cards[0]!=cards[2] && cards[1]!=cards[2]);
            for (auto p : cards) assert(u.available(p));
            assert(u.learn(cards[round%3]));
        }
    }
    Upgrades all;
    for(int i=0;i<PERK_COUNT;i++) {
        auto p = static_cast<Perk>(i);
        for(int j=0;j<info(p).maxLevel;j++) assert(all.learn(p));
        if(info(p).maxLevel) assert(!all.learn(p));
    }
    for(auto p : drawOffers(all,rng)) assert(info(p).maxLevel==0);
}

void testEffects() {
    Player p;
    assert(p.learn(Perk::Wing) && p.learn(Perk::Power) && p.learn(Perk::Pierce));
    std::vector<Bullet> shots;
    p.fire(shots);
    assert(shots.size()==3 && p.bulletPower()==2);
    auto& b=shots.front();
    assert(b.hit(p.posX(),p.posY()-25,10,10,5)==2);
    assert(b.hit(p.posX(),p.posY()-25,10,10,5)==0);
    assert(b.hit(p.posX(),p.posY()-25,10,10,6)==2 && b.expired());
    assert(p.learn(Perk::Barrier) && !p.takeHit() && p.lifeCount()==3);
    assert(p.upgrades().rechargeSeconds()==30);
    p.update(1500,0);
    assert(p.takeHit() && p.lifeCount()==2);
    p.update(28500,0);
    assert(!p.takeHit() && p.lifeCount()==2);
    p.learn(Perk::Drain);
    for(int i=0;i<19;i++) p.onKill();
    assert(p.lifeCount()==2); p.onKill(); assert(p.lifeCount()==3);
    p.learn(Perk::Magnet);
    Item item(p.posX()+140,p.posY(),Item::Type::Shot);
    for(int i=0;i<18;i++) item.update(p);
    assert(p.shotCount()==2);
    p.learn(Perk::Beam);
    Volley incoming;
    p.cast(VK_SPACE,incoming); p.update(100,0);
    assert(p.beamDamage(360,100,20,20)==6);
    p.reset();
    for(int i=0;i<3;i++) assert(p.learn(Perk::Critical));
    bool crit=false,plain=false;
    for(int i=0;i<1400;i++) {
        shots.clear(); p.fire(shots);
        if(shots.empty()) continue;
        int d=shots.front().hit(p.posX(),p.posY()-25,10,10);
        if(d==2) crit=true;
        if(d==1) plain=true;
    }
    assert(crit && plain);
}

void testBossRewards() {
    bestScore=99999999;
    restart();update(3000);player.learn(Perk::Bounty);
    bullets.emplace_back(360,70,10);update(16);
    assert(kills==1 && score==250);
    for(int i=1;i<=12;i++) {
        kills=i*30;
        startBoss();update(2000);onKey('E');
        if(i==2) {
            onKey(VK_SPACE);
            boss->takeDamage(boss->health()-1,false);
            update(100);
        } else {
            bullets.emplace_back(boss->posX(),boss->posY()+10,boss->health());update(16);
        }
        assert(scene==Scene::Upgrade && bossKills==i && !items.empty());
        auto first=offers;
        auto time=survivalMs;
        auto cd=player.skillBar()[2]->remaining();
        int px=player.posX(),py=player.posY();
        for(int j=0;j<600;j++) update(16);
        assert(offers==first && survivalMs==time && cd==player.skillBar()[2]->remaining());
        onKey('P');onKey('Q');onKey(VK_SHIFT);
        assert(scene==Scene::Upgrade && player.posX()==px && player.posY()==py && !items.empty());
        int slot=i%3,prev=player.upgrades().level(first[slot]);
        if(slot==0) onKey('1');
        if(slot==1){onKey(VK_RIGHT);onKey(VK_RETURN);}
        if(slot==2) onKey(VK_NUMPAD3);
        onKey(VK_RETURN);onKey('1');
        assert(scene==Scene::Playing && player.upgrades().level(first[slot])==prev+1);
        int sum=0;for(int k=0;k<PERK_COUNT;k++) sum+=player.upgrades().level(static_cast<Perk>(k));
        assert(sum==i+1);
    }
    restart();
    for(int k=0;k<PERK_COUNT;k++) assert(!player.upgrades().level(static_cast<Perk>(k)));
}

int main(){
    srand(42); offerRng.seed(21);
    testOffers(); testEffects(); testBossRewards();
    puts("V2.1 passed");
}
