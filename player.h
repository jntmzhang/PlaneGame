#pragma once
#include "aircraft.h"
#include "tech.h"
#include "physics.h"
#include "equipment.h"
#include "skills.h"
#include "weapon.h"
#include "upgrades.h"
#include <cstdlib>
#include <array>

// 玩家拥有自己的四个技能。只把已经发射的子弹交给场景管理。
class Player {
    std::unique_ptr<Aircraft> craft=makeAircraft(Model::Sky);
    Tuning stats=craft->tuning();
    static constexpr int PROTECTION_MS = 1500;
    static constexpr int SCORE_PER_SPEED = 2000;
    int x = WIDTH/2, y = HEIGHT-98;
    physics::Vec remainder{};
    int lives = craft->lives, protectionMs = 0;
    int shots = 1, damage = 1, rate = 1;
    tech::Levels bonus{};
    Arsenal arsenal;
    gear::Setup equipped{};
    const gear::Stats& mods() const {return equipped[arsenal.selected()];}
    FireContext loadout() const {
        FireContext c{x,y,shots,bulletPower(),rate,critChance(),
                perks.level(Perk::Pierce)>0,perks.level(Perk::Wing)>0,stats.railMultiplier,stats.rayBonus,bonus[tech::Speed]};
        if(arsenal.selected()==3)c.rayBonus+=mods()[gear::Special];
        else c.extraPierce=mods()[gear::Special];
        c.bossBonus=mods()[gear::BossBonus];
        for(int i=0;i<gear::Types;++i)c.gearSpeed[i]=equipped[i][gear::Speed];
        return c;
    }
    Upgrades perks;
    DashSkill dash;
    ClearSkill clearScreen;
    ShieldSkill shield;
    LaserSkill laser;

    std::array<Skill*,4> skills() { return {&dash,&clearScreen,&shield,&laser}; }
public:
    static constexpr int MAX_LIVES = 5, MAX_SHOTS = 5, MAX_DAMAGE = 5, MAX_RATE = 6;
    int posX() const { return x; }
    int posY() const { return y; }
    int maxLives() const { return MAX_LIVES+bonus[tech::Life]; }
    void equip(const gear::Inventory& bag){equipped=bag.setup();}
    int critChance() const { return std::min(100,mods()[gear::Critical]+bonus[tech::Critical]+20*perks.level(Perk::Critical)); }
    int lifeCount() const { return lives; }
    int shotCount() const { return shots; }
    int shotDamage() const { return damage; }  // 只用于基础道具的上限判定
    int bulletPower() const { return damage + mods()[gear::Power] + bonus[tech::Attack] + perks.level(Perk::Power); }
    const Upgrades& upgrades() const { return perks; }
    bool learn(Perk p) { return perks.learn(p); }
    void onKill() { if (perks.healOnKill()) addLife(); }
    int fireRate() const { return rate; }
    int speed(int score) const { return craft->speed + std::min(3,score/SCORE_PER_SPEED); }
    std::array<const Skill*,4> skillBar() const { return {&dash,&clearScreen,&shield,&laser}; }

    const Aircraft& aircraft() const { return *craft; }
    int capacity() const { return stats.defense; }
    void deploy(Model model) {
        craft=makeAircraft(model);
        reset();
    }
    void reset() {
        stats=craft->tuning();
        remainder={};
        x = WIDTH/2;
        y = HEIGHT-98;
        perks = {};
        bonus = {};
        equipped = {};
        lives = craft->lives;
        if(stats.wings) perks.learn(Perk::Wing);
        shots = damage = rate = 1;
        protectionMs = 0;
        arsenal.reset();
        arsenal.select(craft->weaponKey);
        for (Skill* skill : skills()) {
            skill->configure(stats.cooldownPercent,
                skill==&dash ? stats.dashDiscount : 0,skill==&shield ? stats.shieldExtra : 0);
            skill->reset();
        }
    }
    // 仅正式出击调用。基础属性、机型被动已经由 reset 恢复。
    void applyCareer(int rank,const std::array<int,3>& boost,const tech::Levels& levels={}) {
        bonus=tech::bonuses(levels);
        damage=1+boost[0];
        rate=1+boost[1];
        lives=std::min(maxLives(),craft->lives+boost[2]+bonus[tech::Life]);
        int percent=100-5*(rank-1);
        for(Skill* skill:skills())
            skill->cooldownMs=skill->cooldownMs*percent*(100-bonus[tech::Skill])/10000;
        shield.durationMs=shield.durationMs*(100+bonus[tech::Skill])/100;
    }
    void resize(int w,int h) {
        x = MulDiv(x,w,WIDTH);
        y = MulDiv(y,h,HEIGHT);
    }
    void regroup(){ remainder={}; x=WIDTH/2; y=HEIGHT-98; }
    void prepareBoss() { y = std::max(y,210); }
    void moveDemo(int direction) {
        x = std::clamp(x + 6*direction,20,WIDTH-20);
        y = HEIGHT-90;
    }
    bool cast(int code, Volley& incoming) {
        for (Skill* skill : skills())
            if (skill->hotkey == code) return skill->tryCast({x,y,incoming});
        return false;
    }
    int beamDamage(int cx,int cy,int halfW,int halfH) const {
        return laser.damageAt(x,y,cx,cy,halfW,halfH,stats.laserBonus+2*perks.level(Perk::Beam));
    }
    void update(int ms,int score,physics::Motion motion={}) {
        perks.update(ms);
        for (Skill* skill : skills()) skill->update(ms);
        protectionMs = std::max(0,protectionMs-ms);
        double step=speed(score)*motion.control;
        int horizontal=(key(VK_RIGHT) || key('D'))-(key(VK_LEFT) || key('A'));
        int vertical=(key(VK_DOWN) || key('S'))-(key(VK_UP) || key('W'));
        x+=physics::pixels(horizontal*step+motion.drift.x,remainder.x);
        y+=physics::pixels(vertical*step+motion.drift.y,remainder.y);
        x = std::clamp(x,20,WIDTH-20);
        y = std::clamp(y,55,HEIGHT-95);
    }
    int wingX(int side) const { return std::clamp(x+side*53,12,WIDTH-12); }
    bool selectWeapon(int code) { return arsenal.select(code); }
    const Arsenal& weapons() const { return arsenal; }
    void fire(std::vector<Bullet>& out) { arsenal.fire(loadout(),out); }
    void drawWeapon(HDC dc) const {
        arsenal.list()[arsenal.selected()]->draw(dc,loadout());
    }

    // 只有真正失去一条命才返回 true。
    bool takeHit() {
        if (lives == 0 || protectionMs > 0 || dash.active() || shield.active()) return false;
        if (perks.blockHit()) {
            protectionMs = PROTECTION_MS;
            return false;
        }
        lives--;
        if (lives > 0) protectionMs = PROTECTION_MS;
        return true;
    }
    // 防线失守直接损失生命，闪避、个人护盾和受击保护不能抵消。
    void breach() {
        if(lives>0) --lives;
        protectionMs=std::max(protectionMs,PROTECTION_MS);
    }
    void addLife() { lives = std::min(maxLives(),lives+1); }
    void addShot() { shots = std::min(MAX_SHOTS,shots+1); }
    void addDamage() { damage = std::min(MAX_DAMAGE,damage+1); }
    void addRate() { rate = std::min(MAX_RATE,rate+1); }
    void grantShield() { protectionMs = 8000; }

    void drawSkills(HDC dc) const {
        for (const Skill* skill : skillBar())
            if (skill->active()) skill->draw(dc,x,y);
    }
    void draw(HDC dc,bool attached=false) const {
        if (protectionMs > 0 && (protectionMs/100)%2 == 0) {
            box(dc,x-20,y-16,3,32,RGB(255,255,255));
            box(dc,x+17,y-16,3,32,RGB(255,255,255));
        }
        if (perks.level(Perk::Wing)) {
            for (int side : {-1,1}) {
                int wx = wingX(side);
                if(attached){
                    box(dc,std::min(x,wx),y+6,abs(x-wx),4,RGB(61,123,160));
                    box(dc,wx-4,y-7,8,20,RGB(88,206,241));
                    box(dc,wx-2,y-11,4,14,RGB(255,211,103));
                    continue;
                }
                if(art::falcon.draw(dc,wx-13,y-5,26,26)){
                    art::engine.draw(dc,wx-4,y+16,8,8);
                    continue;
                }
                box(dc,wx-11,y+10,22,4,RGB(96,167,253));
                box(dc,wx-4,y+1,8,18,RGB(90,229,246));
                box(dc,wx-2,y+17,4,5,RGB(255,189,85));
            }
        }
        if (perks.barrierReady())
            for (int side : {-1,1}) box(dc,x+side*21-2,y-14,4,26,RGB(144,255,162));
        fighter(dc,x,y,2,arsenal.list()[arsenal.selected()]->color,int(craft->model));
    }
};
