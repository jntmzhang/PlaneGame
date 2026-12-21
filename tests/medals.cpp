#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

int main(){
    using namespace medals;
    tech::rules=tech::defaults;
    EventBus bus;
    ProfileData sample;
    bus.subscribe(EventType::EnemyDown,[](ProfileData& p,const GameEvent&){++p.gold;});
    bus.subscribe(EventType::EnemyDown,[](ProfileData& p,const GameEvent&){++p.book.kills;});
    bus.publish(sample,{EventType::BossDown});assert(sample.gold==200 && !sample.book.kills);
    bus.publish(sample,{EventType::EnemyDown});assert(sample.gold==201 && sample.book.kills==1);

    wchar_t root[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root) && GetTempFileNameW(root,L"pg2",0,file));
    FILE* f=_wfopen(file,L"w");assert(f);
    fputs("PlaneGame5 100 3 0\n1 0 0 0 0 0 0 0 0 3 3 3 3 3 2 3 3 3 3 5 5 5 5 5 5 5 0 3",f);
    fclose(f);
    career.load(file);
    const auto& p=career.get();
    const auto& book=p.book;
    assert(!career.error() && book.ready()==6 && p.gold==100);
    assert(book.status[medals::Escape]==Locked && book.status[Ace]==Locked && book.status[Galaxy]==Locked);
    assert(career.claim(medals::Escape).result==Result::Nothing && career.claim(-1).result==Result::Nothing);
    HANDLE locked=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    assert(locked!=INVALID_HANDLE_VALUE);
    assert(career.claim().result==Result::SaveFailed && book.ready()==6 && p.gold==100);
    CloseHandle(locked);

    selected=7;onKey(VK_RETURN);assert(scene==Scene::Medals);
    onKey('1');onKey(VK_RETURN);assert(book.status[FirstBoss]==Claimed && p.gold==200);
    onKey(VK_RETURN);assert(p.gold==200);
    onKey(VK_ESCAPE);assert(scene==Scene::Menu);
    career.load(file);assert(!career.error() && book.ready()==5 && p.gold==200);
    assert(stages.start(5,p));stages.losses=1;stages.clear(career,earnings,0);
    assert(book.status[medals::Escape]==Locked);
    stages.reset();stages.clear(career,earnings,1);
    assert(book.status[medals::Escape]==Ready && p.stars[5]==2);
    stages.reset();stages.clear(career,earnings,0);
    assert(book.status[Galaxy]==Ready && book.ready()==7);
    scene=Scene::Clear;onKey('C');int before=p.gold;
    onKey('F');assert(p.gold==before+5200 && book.ready()==0);
    onKey('F');assert(p.gold==before+5200);
    onKey(VK_ESCAPE);assert(scene==Scene::Clear);
    career.load(file);assert(book.complete()==8 && !book.ready() && p.gold==before+5200);
    assert(DeleteFileW(file));

    // 在不同 Progress 实例之间只靠存档恢复，验证没有时间相关的领取门槛。
    {
        Progress first;
        first.load(file);
        first.earn(4,GameEvent{EventType::EnemyDown});
        first.earn(80,GameEvent{EventType::BossDown});
        assert(first.get().book.ready()==1);
    }
    {
        Progress next;
        next.load(file);
        assert(next.get().book.kills==1 && next.get().book.ready()==1);
        assert(next.claim().coins==100 && next.get().gold==384);
    }
    {
        Progress last;
        last.load(file);
        assert(last.claim().result==Result::Nothing && last.get().gold==384);
        assert(last.get().book.status[FirstBoss]==Claimed);
    }
    assert(DeleteFileW(file));

    Progress fresh;
    fresh.earn(30000);
    for(int i=0;i<999;++i)fresh.earn(0,GameEvent{EventType::EnemyDown});
    assert(fresh.get().book.status[Ace]==Locked);
    fresh.earn(0,GameEvent{EventType::EnemyDown});
    assert(fresh.claim(Ace).coins==500);
    for(int i=0;i<tech::Count;++i)
        for(int n=0;n<tech::rules[i].maximum;++n)assert(fresh.research(i)==Purchase::Success);
    for(int i=0;i<escort::Count;++i)
        for(int n=0;n<escort::MaxLevel;++n)assert(fresh.changeDrone(i,true)==Purchase::Success);
    assert(fresh.claim().coins==1800);
    fresh.earn(0,GameEvent{EventType::BossDown});
    fresh.earn(2000000000);
    assert(fresh.claim().result==Result::BalanceLimit && fresh.get().book.ready()==1);

    stages.endless();career.load(L"");scene=Scene::Menu;
    onKey(VK_RETURN);onKey('C');onKey(VK_ESCAPE);assert(scene==Scene::Hangar);
    onKey(VK_RETURN);update(3000);bestScore=999999;
    defeatEnemy(0);assert(book.kills==1);
    kills=30;startBoss();update(2000);boss->takeDamage(999999,false);defeatBoss();
    assert(book.status[FirstBoss]==Ready && book.kills==1);
    puts("V3.2 events, migration, unlocks, reloading and claim rollback passed");
}
