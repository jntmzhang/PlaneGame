#include "sound.h"
#include "stage.h"
StageManager stages;
Progress career;
Earnings earnings;
int difficulty=1;
const Difficulty& mode(){ return modes[career.get().mode]; }
#include "effects.h"
#include "enemy.h"
#include "player.h"
#include "drone.h"
escort::Squadron squad;
#include "boss.h"
#include "item.h"
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <vector>
#include <algorithm>

const int ENEMY_START_SPEED = 2;
const int ENEMY_MAX_SPEED = 4;
const int KILLS_PER_SPEED = 20;  // 每击落一架，普通机每帧多移动 1/20 像素
const int COUNTDOWN_SECONDS = 3;  // 开局准备时间
const int KILLS_PER_ENEMY = 4;    // 每击落几架增加一架
const int MAX_ENEMIES = 6;        // 最多同时出现几架（最多可设为 7）

const int KILLS_PER_HP = 6;
const int MAX_HP = 15;
// 基础血量从 2 开始，每击落 6 架成长一点，保留各机型的血量倍率。
int enemyHealth(int count){ return std::max(1,(std::min(MAX_HP,2+count/KILLS_PER_HP)*mode().hp+50)/100); }

Player player;
Offers offers{};
int choice = 0;
std::mt19937 offerRng;
std::unique_ptr<Boss> boss;
bool bossActive() { return boss && boss->active(); }
std::vector<Bullet> bullets;
std::vector<Item> items;
struct Reward { int x, y, points, frames; };
std::vector<Reward> rewards;
int score, kills, bestScore;
std::wstring recordPath;
bool saveFailed = false;

// 用 exe 所在目录保存纪录，从 VS Code 和双击启动都读取同一份。
void loadRecord() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    recordPath = path;
    recordPath = recordPath.substr(0, recordPath.find_last_of(L"\\") + 1) + L"highscore.txt";
    FILE* file = _wfopen(recordPath.c_str(), L"r");
    if (file) {
        if (fscanf(file, "%d", &bestScore) != 1 || bestScore < 0) bestScore = 0;
        fclose(file);
    }
}

void addScore(int points) {
    score += points;
    if (stages.active() || score <= bestScore) return;
    bestScore = score;
    FILE* file = _wfopen(recordPath.c_str(), L"w");
    saveFailed = !file;
    if (file) {
        int result = fprintf(file, "%d\n", bestScore);
        saveFailed = fclose(file) != 0 || result < 0;
    }
}
// 一个时刻只显示一个场景。暂停时记住上一个场景。
enum class Scene { Menu, Map, Clear, Warehouse, Medals, Drones, Tech, Shop, Hangar, Demo, BossDemo, Ranking, Settings, Countdown, Playing, Warning, Upgrade, Paused, Result };
Scene scene = Scene::Menu, beforePause;
bool settingsFromPause=false;
std::unique_ptr<Aircraft> preview;
int defense=4, escaped=0, breaches=0, alertMs=0, guardKills=0, guardMs=0;
bool lostLife=false;
Scene shopOrigin;
int product=0;
bool confirming=false;
std::wstring notice;
struct WarehouseView {
    Scene origin=Scene::Menu;
    int filter=-1,cursor=0,confirmId=0;
    bool byGrade=false;
    std::vector<int> ids;
    std::wstring message;
    int selectedId() const {return ids.empty()?0:ids.at(cursor);}
    void refresh(int keep=0){
        const auto& bag=career.get().inventory;
        ids.clear();confirmId=0;message.clear();
        for(auto it=bag.items.rbegin();it!=bag.items.rend();++it)
            if(filter<0 || it->type==filter)ids.push_back(it->id);
        if(byGrade)std::stable_sort(ids.begin(),ids.end(),[&](int a,int b){
            return bag.find(a)->grade>bag.find(b)->grade;
        });
        auto pos=std::find(ids.begin(),ids.end(),keep);
        cursor=pos==ids.end()?std::clamp(cursor,0,std::max(0,int(ids.size())-1)):int(pos-ids.begin());
    }
    void open(){
        origin=scene;scene=Scene::Warehouse;cursor=0;filter=-1;byGrade=false;
        refresh();
    }
    void keyPress(int k){
        if(k==VK_ESCAPE){
            if(confirmId)confirmId=0;
            else scene=origin;
            return;
        }
        int id=selectedId();
        const auto& bag=career.get().inventory;
        auto item=bag.find(id);
        if(confirmId && k!=VK_RETURN){confirmId=0;return;}
        if(k==VK_LEFT || k==VK_RIGHT){
            filter=(filter+1+(k==VK_LEFT?5:1))%6-1;cursor=0;refresh();return;
        }
        if(k==VK_TAB){byGrade=!byGrade;refresh(id);return;}
        if(!item)return;
        int step=(k==VK_DOWN)-(k==VK_UP)+7*((k==VK_NEXT)-(k==VK_PRIOR));
        if(step){cursor=std::clamp(cursor+step,0,int(ids.size())-1);message.clear();return;}
        if(k==VK_DELETE){
            if(item->locked || bag.equipped[item->type]==id){message=L"请先卸下并解锁这件装备";return;}
            confirmId=id;message.clear();return;
        }
        if(k!=VK_RETURN && k!='L')return;
        if(confirmId && id!=confirmId){confirmId=0;return;}
        auto action=confirmId?gear::Action::Recycle:k=='L'?gear::Action::Lock:gear::Action::Equip;
        int coins=gear::prices[item->grade];
        confirmId=0;
        auto result=career.changeGear(id,action);
        if(result!=gear::Result::Ok){
            message=result==gear::Result::Failed?L"存档失败，已撤销操作":result==gear::Result::Full?L"金币余额已满":L"无法操作该装备";
            return;
        }
        player.equip(bag);
        refresh(id);
        if(action==gear::Action::Recycle)message=L"已分解    金币 +"+std::to_wstring(coins);
        else if(action==gear::Action::Lock)message=bag.find(id)->locked?L"已锁定，防止误分解":L"已解除锁定";
        else message=bag.equipped[bag.find(id)->type]==id?L"已装备，切换到对应武器即可生效":L"已卸下，恢复原有武器";
        audio.play(Sound::Swap);
    }
} warehouse;
Scene medalOrigin;
int medalChoice=0;
void openMedals(){
    medalOrigin=scene;
    scene=Scene::Medals;
    notice.clear();
}
void medalKey(int k){
    if(k==VK_ESCAPE){scene=medalOrigin;notice.clear();return;}
    int step=(k==VK_DOWN || k=='S')-(k==VK_UP || k=='W');
    if(step || (k>='1' && k<='9')){
        medalChoice=step?(medalChoice+step+medals::Count)%medals::Count:k-'1';
        notice.clear();audio.play(Sound::Click);return;
    }
    if(k!=VK_RETURN && k!='F')return;
    auto receipt=k=='F'?career.claim():career.claim(medalChoice);
    switch(receipt.result){
        case medals::Result::Paid:
            notice=L"已领取 "+std::to_wstring(receipt.count)+L" 项奖励    金币 +"+std::to_wstring(receipt.coins);
            audio.play(Sound::Upgrade);break;
        case medals::Result::Nothing:
            notice=k=='F'?L"没有待领取的奖励":career.get().book.status[medalChoice]==medals::Claimed?
                L"这份奖励已经领取":L"尚未达成，进度会一直保留";break;
        case medals::Result::SaveFailed:notice=L"存档写入失败，奖励保留，稍后可重试";break;
        case medals::Result::BalanceLimit:notice=L"金币空间不足，奖励保留";break;
    }
}
Scene droneOrigin;
int droneChoice=0;
void openDrones(){
    droneOrigin=scene;scene=Scene::Drones;
    confirming=false;notice.clear();
}
void droneKey(int k){
    if(k==VK_ESCAPE){
        if(confirming)confirming=false;
        else scene=droneOrigin;
        return;
    }
    int step=(k==VK_DOWN || k=='S')-(k==VK_UP || k=='W');
    if(step || (k>='1' && k<='4')){
        droneChoice=step?(droneChoice+step+escort::Count)%escort::Count:k-'1';
        confirming=false;notice.clear();audio.play(Sound::Click);return;
    }
    if(k!=VK_RETURN && k!=VK_SPACE)return;
    bool buy=k==VK_RETURN;
    const auto& p=career.get();
    const auto& fleet=p.fleet;
    int id=droneChoice,price=fleet.cost(id),lv=fleet.levels[id];
    if(!confirming && buy && price && p.gold>=price){confirming=true;return;}
    confirming=false;
    switch(career.changeDrone(id,buy)){
        case Purchase::LockedSave:notice=L"保存失败，操作已撤销";break;
        case Purchase::Poor:notice=L"金币不足";break;
        case Purchase::Maxed:notice=L"已达最高等级";break;
        case Purchase::Locked:notice=lv?L"编队已满，请先卸下一架":L"请先购买这架无人机";break;
        case Purchase::Success:
            if(buy)notice=lv?L"升级成功":fleet.slotOf(id)>=0?L"购买成功，已自动出战":L"已入库，卸下一架后可出战";
            else notice=fleet.slotOf(id)>=0?L"已加入编队":L"已卸下，保留等级";
            audio.play(Sound::Upgrade);break;
    }
}
Scene techOrigin;
int node=0;
void openTech(){
    techOrigin=scene; scene=Scene::Tech;
    confirming=false;notice.clear();
}
void techKey(int k){
    if(k==VK_ESCAPE){
        if(confirming)confirming=false;
        else scene=techOrigin;
        return;
    }
    if(k==VK_RETURN){
        const auto& p=career.get();
        const auto& r=tech::rules[node];
        int price=r.price(p.research[node]);
        if(!confirming && price && r.unlocked(p.research) && p.gold>=price){
            confirming=true; return;
        }
        confirming=false;
        switch(career.research(node)){
            case Purchase::Success:notice=L"升级成功，已永久保存";audio.play(Sound::Upgrade);break;
            case Purchase::LockedSave:notice=L"保存失败，已撤销升级和扣款";break;
            case Purchase::Poor:notice=L"金币不足";break;
            case Purchase::Maxed:notice=L"已满级";break;
            case Purchase::Locked:notice=L"请先完成前置科技";break;
        }
        return;
    }
    int step=(k==VK_DOWN || k=='S')-(k==VK_UP || k=='W');
    if(step || (k>='1' && k<'1'+tech::Count)){
        node=step ? (node+step+tech::Count)%tech::Count : k-'1';
        confirming=false;notice.clear();audio.play(Sound::Click);
    }
}
void shop(int id){
    shopOrigin=scene; scene=Scene::Shop;
    product=id; confirming=false; notice.clear();
}
void shopKey(int k){
    if(k==VK_ESCAPE){
        if(confirming) confirming=false;
        else scene=shopOrigin;
        return;
    }
    if(k==VK_RETURN){
        int price=career.get().cost(product);
        if(!confirming && price && career.get().gold>=price){
            confirming=true; return;
        }
        confirming=false;
        switch(career.buy(product)){
            case Purchase::Success: notice=L"购买成功，已保存";audio.play(Sound::Upgrade);break;
            case Purchase::Locked: break;
            case Purchase::Poor: notice=L"金币不足";break;
            case Purchase::Maxed: notice=L"已达最高等级";break;
            case Purchase::LockedSave: notice=L"无法保存，购买已撤销";break;
        }
        return;
    }
    int step=(k==VK_DOWN || k=='S')-(k==VK_UP || k=='W');
    if(k==VK_LEFT || k==VK_RIGHT || k=='A' || k=='D' || k==VK_TAB)
        product=product<MODEL_COUNT ? MODEL_COUNT : 0;
    else if(step){
        int start=product<MODEL_COUNT ? 0 : MODEL_COUNT;
        int n=start ? 3 : MODEL_COUNT;
        product=start+(product-start+step+n)%n;
    } else return;
    confirming=false;notice.clear();audio.play(Sound::Click);
}
void enterHangar(){
    difficulty=career.get().mode;
    preview=makeAircraft(Model(career.get().last));
    scene=Scene::Hangar;
}
int selected = 0, eliteKills = 0, bossKills = 0, previousBest = 0;
unsigned long long survivalMs = 0;
std::vector<int> ranking;
bool rankingFailed = false;

std::wstring rankingPath() {
    return recordPath.substr(0, recordPath.find_last_of(L"\\") + 1) + L"ranking.txt";
}

void loadRanking() {
    FILE* f = _wfopen(rankingPath().c_str(), L"r");
    if (!f) return;
    int value;
    while (ranking.size() < 10 && fscanf(f, "%d", &value) == 1 && value >= 0)
        ranking.push_back(value);
    fclose(f);
}

void finishGame() {
    if(scene==Scene::Result) return;
    int prior=earnings.total;
    earnings.add(career,kills/5*10+bossKills*20);
    earnings.bonus=earnings.total-prior;
    audio.stopEffects();
    audio.play(Sound::Defeat);
    scene = Scene::Result;
    if(stages.active())return;
    ranking.push_back(score);
    std::sort(ranking.rbegin(), ranking.rend());
    if (ranking.size() > 10) ranking.resize(10);
    FILE* f = _wfopen(rankingPath().c_str(), L"w");
    rankingFailed = !f;
    if (f) {
        for (int value : ranking)
            if (fprintf(f, "%d\n", value) < 0) rankingFailed = true;
        if (fclose(f) != 0) rankingFailed = true;
    }
}
int remainingMs;  // 倒计时剩余毫秒数

// 敌弹单独保存，飞机被击毁后子弹仍会继续飞行。
Volley enemyBullets;
std::unique_ptr<Enemy> enemies[MAX_ENEMIES];
std::unique_ptr<Enemy> demo;
int demoIndex = 0;
int enemyCount;
// 同一数组位置换机后也算新目标，穿透弹按出生编号去重。
int enemyId[MAX_ENEMIES]{}, nextEnemyId = 0;

const int BOSS_INTERVAL = 30;
// 全屏改变实际战场大小，切换时同步移动场上物体。
void resizeField(int w, int h) {
    auto movePoint = [=](int& x, int& y) {
        x = MulDiv(x, w, WIDTH);
        y = MulDiv(y, h, HEIGHT);
    };
    fx::resize(w,h);
    stages.resize(w,h);
    player.resize(w,h);
    if (boss) boss->resize(w,h);
    for (auto& b : bullets) b.resize(w,h);
    for (auto& b : enemyBullets) b.resize(w,h);
    if (demo) demo->resize(double(w)/WIDTH, double(h)/HEIGHT);
    for (auto& r : rewards) movePoint(r.x, r.y);
    for (auto& item : items) item.resize(w,h);
    for (int i = 0; i < enemyCount; i++)
        enemies[i]->resize(double(w)/WIDTH, double(h)/HEIGHT);
    WIDTH = w;
    HEIGHT = h;
}

double enemySpeed() {
    double speed = ENEMY_START_SPEED + double(kills) / KILLS_PER_SPEED;
    if (speed > ENEMY_MAX_SPEED) speed = ENEMY_MAX_SPEED;
    return speed*mode().speed/100.;
}

// 击落 10 架后解锁精英，每多击落两架增加 1 个百分点。
int eliteChance() {
    return kills < unlockAt(Kind::Elite) ? 0 : std::min(50, 5 + (kills - unlockAt(Kind::Elite)) / 2);
}

// 先按原有概率抽精英，再决定非精英机型。危险机型各自最多同时一架。
Kind chooseKind(int index) {
    if (rand() % 100 < eliteChance()) return Kind::Elite;
    int roll = rand() % 100;
    Kind kind = roll < 18 ? Kind::Scout : roll < 27 ? Kind::Transport :
                roll < 41 ? Kind::Tracker : roll < 53 ? Kind::Bomber :
                roll < 63 ? Kind::Sniper : Kind::Fighter;
    if (kills < unlockAt(kind)) return Kind::Fighter;
    if (kind == Kind::Tracker || kind == Kind::Bomber || kind == Kind::Sniper)
        for (int i=0; i<enemyCount; i++)
            if (i != index && enemies[i]->kind == kind) return Kind::Fighter;
    return kind;
}

// 横向分成 7 条航道，随机挑选一条没被其他敌机占用的航道。
void newEnemy(int index,bool guard=false) {
    int freeLanes[7];
    int count = 0;
    for (int lane = 0; lane < 7; lane++) {
        bool taken = false;
        for (int i = 0; i < enemyCount; i++) {
            if (i != index && enemies[i]->lane == lane) taken = true;
        }
        if (!taken) freeLanes[count++] = lane;
    }
    int lane = freeLanes[rand() % count];
    int hp = enemyHealth(kills);
    enemyId[index] = ++nextEnemyId;
    if(guard){
        Kind pool[]={Kind::Fighter,Kind::Scout,Kind::Tracker};
        enemies[index]=makeEnemy(pool[rand()%3],lane,hp);
    } else enemies[index] = makeEnemy(stages.active()?stages.current().spawn(nextEnemyId):chooseKind(index), lane, hp);
}

void restart(bool carry=false) {
    stages.reset();
    audio.stopEffects();
    audio.play(Sound::Tick);
    if(preview){
        player.deploy(preview->model);
        preview.reset();
    } else if(!carry) player.reset();
    earnings={};
    player.equip(career.get().inventory);
    if(!carry) squad.deploy(career.get().fleet);
    if(!carry) player.applyCareer(career.get().rank[int(player.aircraft().model)],career.get().boost,career.get().research);
    defense=player.capacity();
    escaped=breaches=alertMs=guardKills=guardMs=0;
    lostLife=false;
    bullets.clear();
    if(carry && !items.empty()){
        auto drop=items.back().kind(); // 首领的保底道具最后加入
        player.regroup();
        items.clear();
        items.emplace_back(player.posX(),player.posY()-65,drop);
    } else items.clear();
    rewards.clear();
    enemyBullets.clear();
    boss = {};
    kills = 0;
    score = 0;
    scene = Scene::Countdown;
    survivalMs = eliteKills = bossKills = 0;
    previousBest = bestScore;
    fx::reset();
    remainingMs = COUNTDOWN_SECONDS * 1000;
    enemyCount = 1;
    for (auto& e : enemies) e.reset();
    enemyId[0] = nextEnemyId = 1;
    enemies[0] = makeEnemy(Kind::Fighter, 3, enemyHealth(0));
    enemies[0]->setStartY(60);
    int formation=stages.active()?stages.current().formation:1;
    if(mode().inferno) formation=std::max(3,formation);
    if(formation>1){
        while(enemyCount<formation){
            newEnemy(enemyCount);
            enemies[enemyCount]->setStartY(-35-48*enemyCount);
            ++enemyCount;
        }
    }
}

void resetDemo() {
    demo = makeEnemy(static_cast<Kind>(demoIndex), 3, 3);
    demo->setStartY(72);
    enemyBullets.clear();
    fx::reset();
}

// 菜单按键只处理按下的瞬间，移动仍在 update() 中连续读取。
void previewBoss(int level, int stage) {
    boss = makeBoss(level);
    enemyBullets.clear();
    if (stage==2) boss->takeDamage(boss->maximum()/2,false);
    if (stage==3) boss->takeDamage(boss->maximum()*3/4,false);
}

void leaveSettings(){
    scene=settingsFromPause ? Scene::Paused : Scene::Menu;
    settingsFromPause=false;
    selected=0;
}

void onKey(int keyCode) {
    if(fx::finale.active && (scene==Scene::Upgrade || scene==Scene::Clear) && keyCode!='M'){
        if(keyCode==VK_SPACE || keyCode==VK_RETURN)fx::reset();
        return;
    }
    if(scene==Scene::Warehouse && keyCode!='M'){warehouse.keyPress(keyCode);return;}
    if(keyCode=='I' && (scene==Scene::Menu || scene==Scene::Hangar || scene==Scene::Paused ||
        scene==Scene::Clear || scene==Scene::Upgrade || scene==Scene::Result)){warehouse.open();return;}
    if(scene==Scene::Medals && keyCode!='M'){medalKey(keyCode);return;}
    if(keyCode=='C' && (scene==Scene::Menu || scene==Scene::Hangar ||
        scene==Scene::Clear || scene==Scene::Result)){openMedals();return;}
    if(scene==Scene::Drones && keyCode!='M'){droneKey(keyCode);return;}
    if((scene==Scene::Menu || scene==Scene::Hangar) && keyCode=='V'){openDrones();return;}
    if(scene==Scene::Tech && keyCode!='M'){techKey(keyCode);return;}
    if((scene==Scene::Menu || scene==Scene::Hangar) && keyCode=='K'){openTech();return;}
    if(keyCode=='M'){ audio.toggleMute(); return; }
    if(scene==Scene::Map){
        int& i=stages.selection;
        if(keyCode==VK_ESCAPE){scene=Scene::Menu;stages.endless();return;}
        if(keyCode==VK_LEFT || keyCode=='A')i=(i+STAGE_COUNT-1)%STAGE_COUNT;
        if(keyCode==VK_RIGHT || keyCode=='D')i=(i+1)%STAGE_COUNT;
        if(keyCode==VK_UP || keyCode==VK_DOWN || keyCode=='W' || keyCode=='S')i=(i+4)%STAGE_COUNT;
        if(keyCode>='1' && keyCode<'1'+STAGE_COUNT)i=keyCode-'1';
        if(keyCode==VK_RETURN && stages.start(i,career.get())) enterHangar();
        audio.play(Sound::Click);return;
    }
    if(scene==Scene::Clear){
        if(keyCode==VK_ESCAPE || keyCode=='G' || (keyCode==VK_RETURN && stages.finalMap())){
            scene=Scene::Map;return;
        }
        if(keyCode=='R')restart();
        else if(keyCode==VK_RETURN)scene=Scene::Upgrade;
        return;
    }
    if(scene==Scene::Shop){shopKey(keyCode);return;}
    if(scene==Scene::Hangar){
        int i=int(preview->model);
        if(keyCode==VK_ESCAPE){ scene=stages.active()?Scene::Map:Scene::Menu; preview.reset(); return; }
        if(keyCode=='T' || (keyCode==VK_RETURN && !career.get().rank[i])){shop(i);return;}
        if(keyCode==VK_UP || keyCode=='W' || keyCode==VK_DOWN || keyCode=='S'){
            difficulty=(difficulty+((keyCode==VK_UP || keyCode=='W') ? MODE_COUNT-1 : 1))%MODE_COUNT;
            audio.play(Sound::Click);return;
        }
        if(keyCode==VK_RETURN){ if(career.choose(i,difficulty)) restart(); return; }
        if(keyCode==VK_LEFT || keyCode=='A') i=(i+MODEL_COUNT-1)%MODEL_COUNT;
        else if(keyCode==VK_RIGHT || keyCode=='D') i=(i+1)%MODEL_COUNT;
        else if(keyCode>='1' && keyCode<'1'+MODEL_COUNT) i=keyCode-'1';
        else return;
        preview=makeAircraft(Model(i));
        audio.play(Sound::Swap);
        return;
    }
    if(scene==Scene::Result && keyCode=='G'){ enterHangar(); return; }
    if(scene==Scene::Paused && keyCode=='V'){
        settingsFromPause=true;
        scene=Scene::Settings;
        selected=0;
        return;
    }
    if(scene==Scene::Settings && keyCode==VK_ESCAPE){ leaveSettings(); return; }
    if (scene == Scene::Menu && keyCode == 'B') {
        scene = Scene::BossDemo;
        player.reset();
        player.moveDemo(0);
        previewBoss(1,1);
        return;
    }
    if (scene == Scene::BossDemo) {
        int level = boss->rank();
        if (keyCode == VK_ESCAPE) {
            scene = Scene::Menu;
            boss.reset();
            enemyBullets.clear();
            fx::reset();
        } else if (keyCode == VK_LEFT || keyCode == VK_RIGHT) {
            int step = keyCode==VK_RIGHT ? 1 : 2;
            previewBoss((level-1+step)%3+1,static_cast<int>(boss->currentStage()));
        } else if (keyCode>='1' && keyCode<='3') previewBoss(level,keyCode-'0');
        return;
    }
    if (scene == Scene::Upgrade) {
        if (keyCode == VK_LEFT || keyCode == 'A') choice = (choice+2)%3;
        if (keyCode == VK_RIGHT || keyCode == 'D') choice = (choice+1)%3;
        if (keyCode >= VK_NUMPAD1 && keyCode <= VK_NUMPAD3)
            keyCode = '1' + keyCode - VK_NUMPAD1;
        if (keyCode >= '1' && keyCode <= '3') {
            choice = keyCode-'1';
            keyCode = VK_RETURN;
        }
        if (keyCode == VK_RETURN && player.learn(offers[choice])) {
            audio.play(Sound::Upgrade);
            if(stages.active() && stages.next(career.get())) restart(true);
            else scene = Scene::Playing;
        }
        return;
    }
    if ((scene==Scene::Playing || scene==Scene::Countdown) && player.selectWeapon(keyCode)) {
        audio.play(Sound::Swap);
        return;
    }
    if (scene == Scene::Playing && player.cast(keyCode,enemyBullets)) {
        fx::pulse(player.posX(),player.posY(),keyCode=='Q'?185:62,330,
            keyCode=='E'?fx::Green:keyCode==VK_SPACE?fx::Plasma:fx::Ice);
        audio.play(keyCode==VK_SHIFT ? Sound::Dash : keyCode=='Q' ? Sound::Clear :
                   keyCode=='E' ? Sound::Shield : Sound::Laser);
        return;
    }
    if (scene == Scene::Menu && keyCode == 'H') {
        scene = Scene::Demo;
        player.reset();
        player.moveDemo(0);
        demoIndex = 0;
        resetDemo();
        return;
    }
    if (scene == Scene::Demo) {
        if (keyCode == VK_ESCAPE) {
            scene = Scene::Menu;
            demo.reset();
            enemyBullets.clear();
            fx::reset();
        } else if (keyCode == VK_LEFT || keyCode == VK_RIGHT || keyCode == VK_RETURN) {
            int direction = keyCode == VK_LEFT ? -1 : keyCode == VK_RIGHT ? 1 : 0;
            demoIndex = (demoIndex + direction + KIND_COUNT) % KIND_COUNT;
            resetDemo();
        }
        return;
    }
    if (scene == Scene::Menu || scene == Scene::Settings) {
        int count = scene==Scene::Menu ? 10 : 8;
        int dir=(keyCode==VK_RIGHT || keyCode=='D')-(keyCode==VK_LEFT || keyCode=='A');
        if(scene==Scene::Settings && selected<3 && dir){
            audio.adjust(selected,5*dir);
            audio.play(Sound::Click);
            return;
        }
        if(keyCode==VK_UP || keyCode==VK_DOWN || keyCode=='W' || keyCode=='S' || keyCode==VK_RETURN)
            audio.play(Sound::Click);
        if (keyCode == VK_UP || keyCode == 'W') selected = (selected + count - 1) % count;
        if (keyCode == VK_DOWN || keyCode == 'S') selected = (selected + 1) % count;
        if (keyCode == VK_RETURN) {
            if (scene == Scene::Menu) {
                if (selected == 0){ stages.endless(); enterHangar(); }
                else if(selected==1) scene=Scene::Map;
                else if(selected==4) scene=Scene::Ranking;
                else if (selected == 2) scene = Scene::Settings;
                else if(selected==3) shop(career.get().last);
                else if(selected==5) openTech();
                else if(selected==6) openDrones();
                else if(selected==7) openMedals();
                else if(selected==8) warehouse.open();
                else PostQuitMessage(0);
                selected = 0;
            } else if(selected==7)leaveSettings();
            else if(selected>=3){
                if(selected==3)scrollStars=!scrollStars;
                if(selected==4){showEffects=!showEffects;if(!showEffects)fx::clearParticles();}
                if(selected==5){showDamage=!showDamage;if(!showDamage)fx::numbers.clear();}
                if(selected==6){shakeEnabled=!shakeEnabled;fx::camera={};}
                fx::saveOptions();
            }
        }
    }
    if (keyCode == 'P') {
        if (scene == Scene::Paused) scene = beforePause;
        else if (scene == Scene::Playing || scene == Scene::Countdown || scene == Scene::Warning) {
            beforePause = scene;
            scene = Scene::Paused;
        }
    }
    if (scene == Scene::Result && keyCode == 'R') restart();
    if (keyCode == VK_ESCAPE) {
        if (scene == Scene::Ranking || scene == Scene::Result) {
            scene = Scene::Menu;
            stages.endless();
            selected = 0;
        } else PostQuitMessage(0);
    }
}

// 每个对象只更新自身。遍历结束后再批量移除失效的对象。
template<class T>
void removeExpired(std::vector<T>& objects) {
    objects.erase(std::remove_if(objects.begin(),objects.end(),
        [](const T& obj) { return obj.expired(); }),objects.end());
}

void hitPlayer() {
    if (!player.takeHit()) return;
    ++stages.losses;
    audio.play(Sound::Hurt);
    explode(player.posX(),player.posY(),24);
    fx::camera.kick(5,210);
    fx::pulse(player.posX(),player.posY(),78,320,fx::Pink);
    if (player.lifeCount() == 0) finishGame();
}

void updateEnemyBullets(bool practice = false) {
    for (auto& b : enemyBullets)
        if (b.update(player.posX(),player.posY(),practice)) hitPlayer();
    removeExpired(enemyBullets);
}

// 每次跨过 30 架的门槛时，只在击杀发生的那一帧调用。
void startBoss() {
    audio.play(Sound::Warning);
    guardMs=mode().inferno?800:1500;
    scene = Scene::Warning;
    remainingMs = 2000;
    boss = makeBoss(stages.active()?stages.current().rank:kills/BOSS_INTERVAL);
    boss->scaleHealth(mode().hp);
    enemyBullets.clear();
    bullets.clear();
    player.prepareBoss();
}

void defeatBoss() {
    audio.play(Sound::Heavy);
    bossKills++;
    earnings.add(career,80,GameEvent{EventType::BossDown});
    enemyCount=0; // 清退尚在场上的护卫，再生成下一波普通敌机
    defense=player.capacity();
    alertMs=0;
    fx::beginFinale(boss->posX(),boss->posY());
    int points = boss->points();
    addScore(points);
    rewards.push_back({boss->posX(), boss->posY(), points, 40});
    Item::drop(items,boss->posX(),boss->posY(),player,true);
    enemyBullets.clear();
    bullets.clear();
    // 每次击败 Boss 只抽一次，绘制和切换选项都不会重抽。
    offers = drawOffers(player.upgrades(),offerRng);
    choice = 0;
    if(stages.active()){
        stages.clear(career,earnings,escaped);
        scene=Scene::Clear;
        audio.play(Sound::Upgrade);
        return;
    }
    scene = Scene::Upgrade;
    // 分批从上方进入，给玩家留出接道具的时间。
    for (int i = 0; i < MAX_ENEMIES; i++) {
        newEnemy(i);
        enemies[i]->setStartY(-170 - 70 * i);
        enemyCount++;
    }
}

void updateBoss(int ms) {
    size_t incoming=enemyBullets.size();
    boss->update(ms,player.posX(),player.posY(),enemyBullets);
    if(enemyBullets.size()>incoming) audio.play(Sound::Enemy);
    boss->intercept(bullets,player);
    if (boss->threatens(player.posX(),player.posY())) hitPlayer();
    if (scene == Scene::Result) return;

    int x = boss->posX(), y = boss->posY();
    int beam = player.beamDamage(x,y,Boss::HALF_W,Boss::HALF_H);
    fx::impact(x,y,beam,0,false,fx::Ice);
    if (boss->takeDamage(beam,showEffects)) {
        defeatBoss();
        return;
    }
    for (auto& b : bullets) {
        if (boss->takeDamage(b.hit(x,y,Boss::HALF_W,Boss::HALF_H),showEffects)) {
            defeatBoss();
            return;
        }
    }
}

void enemyEscaped(){
    ++escaped;
    lostLife=--defense==0;
    alertMs=1150;
    if(!lostLife){ audio.play(Sound::Tick); return; }
    ++breaches;
    defense=player.capacity();
    ++stages.losses;
    player.breach();
    audio.play(Sound::Hurt);
    if(player.lifeCount()==0) finishGame();
}

// 普通波次立即补位。首领护卫按时钟补位，倒序遍历时可安全移入末尾元素。
void removeEnemy(int index){
    if(!bossActive()){ newEnemy(index); return; }
    --enemyCount;
    if(index!=enemyCount){
        enemies[index]=std::move(enemies[enemyCount]);
        enemyId[index]=enemyId[enemyCount];
    }
    enemies[enemyCount].reset();
}

void defeatEnemy(int index) {
    const Enemy& e = *enemies[index];
    int x = e.posX(), y = e.posY();
    bool guard=bossActive();
    if(guard) ++guardKills; else ++kills;
    bool elite = e.kind == Kind::Elite;
    if (elite) eliteKills++;
    earnings.add(career,guard ? 2 : elite ? 12 : 4,GameEvent{EventType::EnemyDown});
    audio.play(Sound::Explode);
    explode(x, y, elite ? 38 : 22);
    if(elite)fx::camera.kick(3,135);
    player.onKill();
    int points = e.points() + 50*player.upgrades().level(Perk::Bounty);
    addScore(points);
    rewards.push_back({x, std::max(80,y), points, 40});
    Item::drop(items,x,y,player,e.kind == Kind::Transport);
    if (!guard && (stages.active() ? kills>=stages.current().goal : kills % BOSS_INTERVAL == 0)) startBoss();
    // 触发首领时只移除被击落的那架，存活敌机继续作为护卫。
    removeEnemy(index);
}

void updateEnemy(int index, int ms) {
    Enemy& e = *enemies[index];
    size_t incoming=enemyBullets.size();
    e.update(enemySpeed(), player.posX(), player.posY(), ms, enemyBullets, mode().inferno);
    if(enemyBullets.size()>incoming) audio.play(Sound::Enemy);
    int x = e.posX(), y = e.posY();
    int beam = player.beamDamage(x, y, e.radius, e.radius);
    fx::impact(x,y,beam,enemyId[index],false,fx::Ice);
    if (beam > 0 && e.takeDamage(beam, showEffects)) {
        defeatEnemy(index);
        return;
    }
    for (Bullet& b : bullets) {
        int amount = b.hit(x,y,e.radius,e.radius+2,enemyId[index]);
        if (amount > 0 && e.takeDamage(amount,showEffects)) {
            defeatEnemy(index);
            return;
        }
    }
    if (abs(player.posX()-x)<e.radius+16 && abs(player.posY()-y)<e.radius+14) {
        hitPlayer();
        removeEnemy(index);
    } else if (y > HEIGHT + e.radius) {
        enemyEscaped();
        if(scene!=Scene::Result) removeEnemy(index);
    }
}

void updateGuards(int ms){
    guardMs=std::max(0,guardMs-ms);
    if(!guardMs && enemyCount<(mode().inferno?4:3)){
        newEnemy(enemyCount,true);
        ++enemyCount;
        guardMs=mode().inferno ? 950 : std::max(1200,1800-100*(boss->rank()-1));
    }
    for(int i=enemyCount-1;i>=0 && scene==Scene::Playing;--i) updateEnemy(i,ms);
}

// elapsed 是距离上次刷新经过的毫秒数。
void update(DWORD elapsed) {
    if(fx::finale.active && (scene==Scene::Upgrade || scene==Scene::Clear)){
        updateSparks(int(elapsed));
        if(!fx::finale.active)fx::reset();
        return;
    }
    if (scene == Scene::Paused || scene == Scene::Upgrade || settingsFromPause) return;
    if(scene==Scene::Clear){stages.animation=std::min(1000,stages.animation+int(elapsed));updateSparks(int(elapsed));return;}
    if(scene==Scene::Warehouse || scene==Scene::Map || scene==Scene::Medals || scene==Scene::Drones || scene==Scene::Tech)return;
    art::engine.update(elapsed);
    art::shield.update(elapsed);
    if (scrollStars) skyMs += elapsed;
    if (scene == Scene::Menu || scene == Scene::Shop || scene == Scene::Hangar || scene == Scene::Settings || scene == Scene::Ranking) return;
    int ms = static_cast<int>(elapsed);
    updateSparks(ms);
    if (scene == Scene::BossDemo) {
        player.moveDemo(int(key('D'))-int(key('A')));
        size_t incoming=enemyBullets.size();
        boss->update(ms,player.posX(),player.posY(),enemyBullets);
        if(enemyBullets.size()>incoming) audio.play(Sound::Enemy);
        updateEnemyBullets(true);
        return;
    }
    if (scene == Scene::Demo) {
        player.moveDemo(int(key('D'))-int(key('A')));
        size_t incoming=enemyBullets.size();
        demo->update(2.5, player.posX(), player.posY(), ms, enemyBullets);
        if(enemyBullets.size()>incoming) audio.play(Sound::Enemy);
        updateEnemyBullets(true);
        if (demo->posY() > HEIGHT+40) resetDemo();
        return;
    }
    if (scene == Scene::Result) return;
    if (scene == Scene::Countdown || scene == Scene::Warning) {
        int previous=(remainingMs+999)/1000;
        remainingMs -= ms;
        if(remainingMs<=0) audio.play(Sound::Go);
        else if(scene==Scene::Countdown && (remainingMs+999)/1000!=previous) audio.play(Sound::Tick);
        if (remainingMs <= 0) scene = Scene::Playing;
        return;
    }
    alertMs=std::max(0,alertMs-ms);
    survivalMs += elapsed;
    auto motion=stages.advance(ms,player.posX(),player.posY());
    player.update(ms,score,motion);
    if(stages.collide(ms,player.posX(),player.posY()))hitPlayer();
    if(scene==Scene::Result)return;

    // 拾取在射击之前，本帧捡到的升级可立即用于下一轮齐射。
    for (auto& r : rewards) { r.y--; r.frames--; }
    rewards.erase(std::remove_if(rewards.begin(), rewards.end(),
        [](const Reward& r) { return r.frames <= 0; }), rewards.end());
    for (auto& item : items) if(item.update(player)){
        audio.play(Sound::Pickup);
        fx::pulse(player.posX(),player.posY(),54,275,item.tint());
        fx::spray(player.posX(),player.posY(),14,item.tint(),184);
    }
    removeExpired(items);
    size_t before=bullets.size();
    if(!stages.jammed())player.fire(bullets);
    if(player.skillBar()[3]->active() && showEffects){
        int h=player.posY()-54;
        for(int i=0;i<3 && h>0;++i)
            fx::spray(player.posX()+(i%2?1:-1)*19,30+int(fx::roll()*h),1,fx::Ice,112);
    }
    if(bullets.size()>before){
        int selectedWeapon=player.weapons().selected();
        if(selectedWeapon==3 || selectedWeapon==4)
            fx::spray(player.posX(),player.posY()-26,9,selectedWeapon==4?fx::Plasma:fx::Ice,156);
        static constexpr Sound shots[]={Sound::Gun,Sound::Shotgun,Sound::Missile,Sound::Beam,Sound::Rail};
        audio.play(shots[player.weapons().selected()]);
    }
    Targets targets;
    if (bossActive()) boss->addTargets(targets);
    for (int i=0;i<enemyCount;i++)
        targets.push_back({enemies[i]->posX(),enemies[i]->posY(),enemyId[i]});
    escort::Frame frame{ms,player,targets,bullets,enemyBullets,stages.jammed()};
    squad.update(frame);
    for (auto& b : bullets) b.update(targets);
    removeExpired(bullets);

    if (bossActive()) {
        updateGuards(ms);
        if(scene==Scene::Playing) updateBoss(ms);
        if(scene==Scene::Playing) updateEnemyBullets();
        return;
    }

    // 3. 依次更新每架敌机。
    for (int i = 0; i < enemyCount; i++) {
        updateEnemy(i, ms);
        if (scene == Scene::Result || bossActive()) return;
    }

    updateEnemyBullets();
    // 4. 按击落数增加难度，速杀得分不会导致难度跳级。
    int target = mode().inferno ? 3 + kills / 2 : 1 + kills / KILLS_PER_ENEMY;
    if (enemyCount < target && enemyCount < MAX_ENEMIES) {
        newEnemy(enemyCount);
        enemyCount++;
    }
}

void drawEnemyBullets(HDC dc) {
    for (const auto& b : enemyBullets) b.draw(dc);
}

#include "screens.h"

void draw(HDC dc) {
    background(dc,scene==Scene::Menu,stages.number()-1);
    if(fx::finale.active && (scene==Scene::Upgrade || scene==Scene::Clear)){
        int saved=SaveDC(dc);
        auto shift=fx::camera.offset();
        OffsetViewportOrgEx(dc,shift.x,shift.y,nullptr);
        auto& end=fx::finale;
        if(end.elapsed<380 && boss)
            art::commanders.draw(dc,end.x-83,end.y-41,166,83,(boss->rank()-1)%3,BYTE(255-end.elapsed/2));
        player.draw(dc,squad.active());squad.draw(dc,player.posX(),player.posY());
        drawSparks(dc);
        RestoreDC(dc,saved);
        centerText(dc,HEIGHT/2-55,16,white,L"首领击破     空格 跳过");
        return;
    }
    if(scene==Scene::Map){drawMap(dc);return;}
    if(scene==Scene::Clear){drawSparks(dc);drawClear(dc);return;}
    if(scene==Scene::Warehouse){drawWarehouse(dc);return;}
    if(scene==Scene::Medals){drawMedals(dc);return;}
    if(scene==Scene::Drones){drawDrones(dc);return;}
    if(scene==Scene::Tech){drawTech(dc);return;}
    if(scene==Scene::Shop){drawShop(dc);return;}
    if(scene==Scene::Hangar){ drawHangar(dc); return; }
    if (scene == Scene::BossDemo) {
        boss->draw(dc);
        player.draw(dc);
        drawEnemyBullets(dc);
        drawSparks(dc);
        boss->drawStatus(dc);
        box(dc,0,HEIGHT-60,WIDTH,60,RGB(16,32,57));
        centerText(dc,HEIGHT/2-52,16,amber,boss->hint());
        centerText(dc,HEIGHT/2-28,15,white,L"← → 切换 Boss     1 / 2 / 3 切换阶段     A / D 移动     Esc 返回");
        return;
    }
    if (scene == Scene::Upgrade) { drawChoices(dc); return; }
    if (scene == Scene::Demo) {
        demo->draw(dc);
        fighter(dc,player.posX(),player.posY(),2,amber);
        drawEnemyBullets(dc);
        drawSparks(dc);
        drawDemo(dc);
        return;
    }
    if (scene == Scene::Menu || scene == Scene::Settings || scene == Scene::Ranking) {
        drawMenu(dc);
        return;
    }
    if (scene == Scene::Result) { drawSparks(dc); drawResult(dc); return; }
    bool showBattle = scene == Scene::Playing || (scene == Scene::Paused && beforePause == Scene::Playing);
    int world=SaveDC(dc);
    if(scene==Scene::Playing){
        auto shift=fx::camera.offset();
        OffsetViewportOrgEx(dc,shift.x,shift.y,nullptr);
    }
    if (showBattle) {
        stages.draw(dc);
        if(!stages.jammed())player.drawWeapon(dc);
        player.drawSkills(dc);
        if (bossActive()) boss->draw(dc);
    }
    squad.draw(dc,player.posX(),player.posY());
    player.draw(dc,squad.active());
    for (const auto& b : bullets) b.draw(dc);
    for (const auto& item : items) item.draw(dc);
    for (int i=0; i<enemyCount; i++) enemies[i]->draw(dc);
    drawEnemyBullets(dc);
    drawSparks(dc);
    SetTextColor(dc, RGB(255,220,112));
    for (const auto& r : rewards)
        label(dc, r.x-15, r.y-12, L"+" + std::to_wstring(r.points));
    RestoreDC(dc,world);
    SetTextColor(dc, RGB(225,242,255));
    box(dc,0,0,WIDTH,29,RGB(8,18,38));
    box(dc,0,28,WIDTH,1,RGB(39,71,103));
    label(dc, 14, 10, L"得分 " + std::to_wstring(score));
    label(dc, 138, 10, std::wstring(mode().name)+L"  金币 +"+std::to_wstring(earnings.total));
    label(dc, 270, 10, stages.active()?L"关"+std::to_wstring(stages.number())+L" "+std::to_wstring(kills)+L"/"+std::to_wstring(stages.current().goal):L"击落 " + std::to_wstring(kills));
    label(dc, WIDTH-365, 10, L"基础速 " + std::to_wstring(player.speed(score)));
    label(dc, WIDTH-292, 10, L"齐射 " + std::to_wstring(player.shotCount()));
    label(dc, WIDTH-219, 10, L"伤害 " + std::to_wstring(player.bulletPower()));
    label(dc, WIDTH-146, 10, L"攻速 " + std::to_wstring(player.fireRate()));
    label(dc, WIDTH-73, 10, bossActive() ? L"护卫 " + std::to_wstring(enemyCount) : L"敌机 " + std::to_wstring(enemyCount));
    if(showBattle && bossActive()) boss->drawStatus(dc);
    drawWeapons(dc);
    drawSkillBar(dc);
    SetTextColor(dc, RGB(255,139,173));
    label(dc, WIDTH-145, HEIGHT-28, L"生命");
    for (int i = 0; i < player.maxLives(); i++) {
        int x = WIDTH - 105 + i * std::min(19,92/(player.maxLives()-1)), y = HEIGHT - 25;
        COLORREF c = i < player.lifeCount() ? RGB(255,95,146) : RGB(70,78,99);
        box(dc, x+2, y, 4, 2, c);
        box(dc, x+8, y, 4, 2, c);
        box(dc, x, y+2, 14, 4, c);
        for (int j = 1; j <= 3; j++) box(dc, x+2*j, y+4+2*j, 14-4*j, 2, c);
    }
    SetTextColor(dc, RGB(225,242,255));
    if (saveFailed) label(dc, WIDTH-180, HEIGHT-89, L"最高分未能写入文件");
    drawOverlay(dc);
}

Music sceneMusic(){
    if(scene==Scene::Result) return Music::Silent;
    if(stages.active() && (scene==Scene::Countdown || scene==Scene::Playing || scene==Scene::Paused || scene==Scene::Clear || scene==Scene::Upgrade || settingsFromPause) && !bossActive())
        return Music(int(Music::Sector1)+stages.number()-1);
    if(scene==Scene::BossDemo || scene==Scene::Warning) return Music::Boss;
    if(scene==Scene::Playing || scene==Scene::Paused || settingsFromPause)
        return bossActive() ? Music::Boss : Music::Flight;
    if(scene==Scene::Countdown || scene==Scene::Demo || scene==Scene::Upgrade) return Music::Flight;
    return Music::Menu;
}

void gameTick(DWORD ms){
    update(ms);
    audio.music(sceneMusic());
    audio.pump(scene==Scene::Paused || (scene==Scene::Warehouse && warehouse.origin==Scene::Paused));
}

int main() {
    if(!art::load())
        MessageBoxW(nullptr,L"图片缺失或格式不正确。请检查游戏目录中的 assets 文件夹。部分图形将使用简化外观。",L"飞机大战 V3.4",MB_OK|MB_ICONWARNING);
    loadRecord();
    career.seedLoot(unsigned(time(nullptr)) ^ GetTickCount() ^ GetCurrentProcessId());
    fx::loadOptions(recordPath.substr(0,recordPath.find_last_of(L"\\")+1)+L"visuals.txt");
    tech::load(art::folder()+L"tech.cfg");
    career.load(recordPath.substr(0,recordPath.find_last_of(L"\\")+1)+L"progress.txt");
    audio.load(art::folder()+L"audio\\", recordPath.substr(0,recordPath.find_last_of(L"\\")+1)+L"volume.txt");
    audio.open();
    loadRanking();
    offerRng.seed(static_cast<unsigned>(time(nullptr)) ^ GetTickCount());
    srand(static_cast<unsigned>(time(nullptr)));
    return runWindow(gameTick, draw, resizeField, onKey);
}
