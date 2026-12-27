// 单独编译这个测试入口。使用固定随机种子，不写入玩家的存档。
#include "../window.h"
#include <cassert>
bool noInput(int) { return false; }
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

#include <type_traits>
int main() {
    static_assert(std::is_abstract_v<Weapon>);
    Player p;
    std::vector<Bullet> out;
    p.fire(out);
    assert(out.size()==1);
    p.selectWeapon('2'); p.fire(out);
    assert(out.size()==6);
    p.selectWeapon('1'); p.fire(out);
    assert(out.size()==6);
    for(int i=0;i<12;i++) p.fire(out);
    assert(out.size()==7);
    auto pellet=out[1];
    for(int i=0;i<42;i++) pellet.update();
    assert(!pellet.expired());
    pellet.update(); assert(pellet.expired());

    p.selectWeapon(VK_NUMPAD3); p.fire(out);
    Bullet missile=out.back();
    p.selectWeapon(VK_TAB);
    assert(p.weapons().selected()==3);
    int damage=0;
    for(int i=0;i<55 && !damage;i++) {
        missile.update({{530,200,9},{350,530,10}});
        damage=missile.hit(530,200,12,12,9);
    }
    assert(damage==2);
    p.fire(out);
    auto ray=out.back();
    ray.update();
    assert(ray.hit(360,120,10,10,1)==1 && ray.hit(360,380,10,10,2)==1);
    assert(!ray.hit(390,120,10,10) && !ray.hit(360,600,10,10));
    ray.update(); assert(ray.expired());
    p.selectWeapon('5'); p.fire(out);
    auto rail=out.back();
    int y=p.posY()-25;
    assert(rail.hit(360,y,10,10,1)==5 && rail.hit(360,y,10,10,1)==0);
    for(int i=2;i<=3;i++) assert(rail.hit(360,y,10,10,i)==5);
    assert(rail.expired());
    p.selectWeapon(VK_TAB); assert(p.weapons().selected()==0);

    restart(); onKey('4'); update(3000); onKey(VK_SPACE);
    assert(player.skillBar()[3]->active());
    bestScore=999999;
    update(16);
    assert(kills==0 && enemies[0]->health()==1 && player.weapons().selected()==3);
    update(84); // 空格技能累计到 100 ms 才造成第一段伤害
    assert(kills==1 && player.beamDamage(360,180,10,10)==4);
    onKey('P'); onKey('1'); update(16);
    assert(scene==Scene::Paused && player.weapons().selected()==3);
    onKey('P'); scene=Scene::Upgrade; offers=drawOffers(player.upgrades(),offerRng);
    onKey('2'); assert(scene==Scene::Playing && player.weapons().selected()==3);
    restart(); assert(player.weapons().selected()==0);
    for(int i=0;i<5;i++) {
        Player test;
        for(int j=0;j<6;j++){ test.addShot();test.addRate();test.addDamage(); }
        test.learn(Perk::Wing); test.selectWeapon('1'+i);
        out.clear(); test.fire(out);
        assert(out.size()==(i==1 ? 11u : 7u));
    }
}
