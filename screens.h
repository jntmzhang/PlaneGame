#pragma once
// 界面绘制集中在这里。所有位置以屏幕中心为基准，切换全屏后仍居中。
const COLORREF cyan = RGB(84,224,249), white = RGB(236,246,255);
const COLORREF muted = RGB(150,180,212), amber = RGB(255,189,85);

void centerText(HDC dc, int y, int size, COLORREF color, const std::wstring& text, int offsetX = 0) {
    HFONT font = CreateFontW(-size, 0, 0, 0, size >= 20 ? FW_BOLD : FW_NORMAL,
        0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Microsoft YaHei UI");
    HGDIOBJ old = SelectObject(dc, font);
    UINT align = SetTextAlign(dc, TA_CENTER);
    COLORREF oldColor = SetTextColor(dc, color);
    label(dc, WIDTH/2 + offsetX, HEIGHT/2 + y, text);
    SetTextColor(dc, oldColor);
    SetTextAlign(dc, align);
    SelectObject(dc, old);
    DeleteObject(font);
}

void panel(HDC dc, int width, int height, COLORREF accent) {
    int x = (WIDTH-width)/2, y = (HEIGHT-height)/2;
    box(dc, x, y, width, height, RGB(16,32,57));
    box(dc, x, y, width, 3, accent);
    box(dc, x, y+height-2, width, 2, RGB(44,73,105));
}

void menuRow(HDC dc, int i, int y, const std::wstring& title) {
    bool active = selected == i;
    box(dc, WIDTH/2-146, HEIGHT/2+y, 292, 43, active ? cyan : RGB(25,45,73));
    centerText(dc, y+7, 20, active ? RGB(7,26,47) : white, title);
}

std::wstring starLine(int n){return std::wstring(n,L'★')+std::wstring(3-n,L'☆');}
void drawMap(HDC dc){
    int cx=WIDTH/2,cy=HEIGHT/2,k=stages.selection;
    auto& a=stages.at(k);
    auto& stars=career.get().stars;
    bool open=!k || stars[k-1];
    int total=0;
    for(int n:stars)total+=n;
    centerText(dc,-294,28,white,L"远征航线",-235);
    centerText(dc,-283,16,amber,L"航线星级    "+std::to_wstring(total)+L" / 24",228);
    for(int i=0;i<STAGE_COUNT;i++){
        int x=(i%4)*164-246,y=-238+(i/4)*145;
        bool unlocked=!i || stars[i-1];
        COLORREF ink=i==k?cyan:unlocked?white:muted;
        box(dc,cx+x-76,cy+y,152,135,i==k?cyan:RGB(39,65,93));
        box(dc,cx+x-74,cy+y+2,148,131,RGB(8,21,42));
        art::sectors.draw(dc,cx+x-72,cy+y+4,144,74,i,unlocked?255:130);
        box(dc,cx+x-72,cy+y+4,32,23,i==k?cyan:RGB(15,33,59));
        centerText(dc,y+6,15,i==k?RGB(4,25,48):white,L"0"+std::to_wstring(i+1),x-56);
        centerText(dc,y+81,17,ink,stages.at(i).name,x);
        centerText(dc,y+106,15,stars[i]?amber:muted,unlocked?starLine(stars[i]):L"未解锁",x);
    }
    centerText(dc,65,17,white,a.story);
    centerText(dc,101,17,cyan,a.hint);
    centerText(dc,144,16,amber,L"击落 "+std::to_wstring(a.goal)+L" 架后挑战首领     通关基础奖励 "+std::to_wstring(a.prize)+L" 金币");
    centerText(dc,180,15,muted,L"通关、零漏敌、零损命各一星    /    后两星每颗额外 10 金币");
    centerText(dc,225,18,open?cyan:amber,open?L"Enter 选择战机":L"先通关上一张地图");
    centerText(dc,270,15,white,L"方向键 或 1 – 8 选择地图      Esc 主菜单");
}
inline constexpr COLORREF gradeColor[]={RGB(215,230,244),RGB(98,239,151),RGB(95,180,255),
    RGB(207,147,255),RGB(255,174,70),RGB(255,100,126)};
std::wstring weaponLabel(int type){return player.weapons().list()[type]->name;}
void lootLine(HDC dc,int y){
    int id=career.lastLoot();
    auto item=career.get().inventory.find(id);
    std::wstring s=id<0?L"仓库已满，本次无法入库":id?L"本次掉落已分解":L"本次未掉落装备";
    if(item)s=std::wstring(career.error()?L"未保存  ":L"已入库  ")+gear::quality[item->grade]+L" · "+weaponLabel(item->type)+L"  #"+std::to_wstring(id);
    centerText(dc,y,16,item?gradeColor[item->grade]:muted,s+L"      I 查看仓库");
}
void drawWarehouse(HDC dc){
    int cx=WIDTH/2,cy=HEIGHT/2;
    auto& v=warehouse;
    const auto& bag=career.get().inventory;
    panel(dc,682,600,cyan);
    centerText(dc,-277,28,white,L"装备仓库",-235);
    centerText(dc,-268,16,muted,L"已收藏  "+std::to_wstring(bag.items.size())+L" / "+std::to_wstring(gear::Capacity));
    centerText(dc,-269,17,amber,L"金币  "+std::to_wstring(career.get().gold),219);
    centerText(dc,-221,16,cyan,L"‹   "+(v.filter<0?std::wstring(L"全部武器"):weaponLabel(v.filter))+L"   ›",-235);
    centerText(dc,-221,15,muted,v.byGrade?L"品质优先":L"最新优先",-91);
    centerText(dc,-221,16,muted,L"同类装备对比",156);
    auto a=bag.find(v.selectedId());
    if(!a){
        centerText(dc,-58,25,white,bag.items.empty()?L"仓库里还没有装备":L"暂未收藏这类武器");
        centerText(dc,2,17,cyan,L"击败首领有 70% 概率额外掉落装备，自动入库");
        centerText(dc,48,15,muted,L"原有五种主武器始终可用，装备只提供额外属性");
    }else{
        int start=v.cursor/7*7;
        for(int j=start;j<std::min(start+7,int(v.ids.size()));++j){
            const auto& p=*bag.find(v.ids[j]);
            int y=-187+51*(j-start);
            bool focus=j==v.cursor;
            auto c=gradeColor[p.grade];
            box(dc,cx-319,cy+y,282,47,focus?cyan:RGB(39,61,86));
            box(dc,cx-315,cy+y+1,277,45,focus?RGB(26,63,89):RGB(10,24,46));
            box(dc,cx-319,cy+y,4,47,c);
            art::icons.draw(dc,cx-307,cy+y+8,29,29,p.type);
            centerText(dc,y+12,16,c,gear::quality[p.grade],-246);
            centerText(dc,y+12,16,white,weaponLabel(p.type),-174);
            centerText(dc,y+13,14,amber,std::wstring(bag.equipped[p.type]==p.id?L"装备 ":L"")+(p.locked?L"锁":L""),-79);
        }
        centerText(dc,178,15,muted,std::to_wstring(v.cursor+1)+L" / "+std::to_wstring(v.ids.size())+L"      PgUp / PgDn 翻页",-176);
        auto color=gradeColor[a->grade];
        box(dc,cx-18,cy-187,335,351,RGB(8,21,40));
        box(dc,cx-18,cy-187,335,3,color);
        centerText(dc,-171,22,color,std::wstring(gear::quality[a->grade])+L" · "+weaponLabel(a->type),148);
        centerText(dc,-135,15,muted,L"#"+std::to_wstring(a->id)+L"    "+std::to_wstring(a->grade)+L" 条随机属性    分解 +"+std::to_wstring(gear::prices[a->grade]),148);
        auto worn=bag.find(bag.equipped[a->type]);
        auto before=worn?worn->bonuses():gear::Stats{};
        auto after=a->bonuses();
        centerText(dc,-95,15,muted,L"属性",60);
        centerText(dc,-95,15,muted,worn?L"已装备":L"原装",170);
        centerText(dc,-95,15,color,L"所选",262);
        const wchar_t* labels[]={L"基础火力",L"射击频率",L"暴击率",L"首领增伤",a->type==3?L"光束增伤":L"额外穿透"};
        for(int i=0;i<gear::Count;++i){
            int y=-61+35*i;
            std::wstring unit=i==gear::Speed||i==gear::Critical?L"%":L"";
            centerText(dc,y,16,white,labels[i],60);
            centerText(dc,y,16,muted,L"+"+std::to_wstring(before[i])+unit,170);
            centerText(dc,y,17,after[i]>before[i]?RGB(101,244,169):after[i]<before[i]?RGB(255,132,121):white,
                L"+"+std::to_wstring(after[i])+unit,262);
        }
        centerText(dc,123,15,color,std::wstring(worn==a?L"已装备 · Enter 卸下":worn?L"Enter 替换同类装备":L"Enter 装备")+(a->locked?L"    已锁定":L""),148);
    }
    std::wstring msg=v.message.empty()?L"同类只能装备一件    ·    装备中或锁定的物品无法分解":v.message;
    if(a && v.confirmId)msg=L"分解 #"+std::to_wstring(a->id)+L" 获得 "+std::to_wstring(gear::prices[a->grade])+L" 金币？不可恢复    Enter 确认    Esc 取消";
    centerText(dc,214,16,amber,msg);
    centerText(dc,258,15,white,L"↑ ↓ 选择   ← → 筛选   Tab 排序   Enter 装卸   L 锁定   Del 分解   Esc 返回");
}

void drawClear(HDC dc){
    panel(dc,550,450,cyan);
    centerText(dc,-191,30,white,stages.finalMap()?L"全线通关":L"区域已夺回");
    centerText(dc,-137,20,cyan,stages.current().name);
    centerText(dc,-100,44,amber,starLine(std::min(stages.stars,1+stages.animation/240)));
    centerText(dc,-23,17,white,L"得分 "+std::to_wstring(score)+L"     漏敌 "+std::to_wstring(escaped)+L"     损命 "+std::to_wstring(stages.losses));
    centerText(dc,21,18,amber,L"本关金币 +"+std::to_wstring(earnings.total)+L"    含通关奖励 "+std::to_wstring(stages.award));
    centerText(dc,67,16,muted,career.error()?L"保存失败，本次进度仅在当前游戏有效":stages.finalMap()?L"外环旗舰已摧毁，远征航道恢复通行。":L"连战保留生命、武器和强化，重玩则重新起步");
    lootLine(dc,101);
    centerText(dc,139,18,cyan,stages.finalMap()?L"Enter 返回地图":L"Enter 选择强化并前往下一关");
    centerText(dc,172,15,white,L"R 重玩本关     C 成就收藏     Esc 返回地图");
}

void drawMedals(HDC dc){
    const auto& p=career.get();
    const auto& book=p.book;
    int cx=WIDTH/2,cy=HEIGHT/2;
    panel(dc,680,606,amber);
    centerText(dc,-283,27,white,L"成就收藏",-235);
    centerText(dc,-276,16,cyan,L"已达成  "+std::to_wstring(book.complete())+L" / 9");
    centerText(dc,-277,17,amber,L"金币  "+std::to_wstring(p.gold),210);
    centerText(dc,-233,15,muted,L"累计击落  "+std::to_wstring(book.kills)+L" 架      /      待领  "+std::to_wstring(book.ready())+L" 项      /      奖励永久保留");
    for(int i=0;i<medals::Count;++i){
        int y=-198+i*45;
        const auto& spec=medals::catalog[i];
        bool focus=i==medalChoice,ready=book.status[i]==medals::Ready,paid=book.status[i]==medals::Claimed;
        COLORREF shade=paid?RGB(119,233,182):ready?amber:muted;
        box(dc,cx-316,cy+y,632,41,focus?cyan:RGB(35,56,84));
        box(dc,cx-313,cy+y+1,628,39,focus?RGB(22,60,88):RGB(9,24,45));
        int x=cx-286;
        for(int side:{-1,1})for(int j=0;j<3;++j)
            box(dc,x+(side<0?-19+j*3:8),cy+y+13+j*4,11-j*3,3,shade);
        centerText(dc,y+9,15,shade,std::to_wstring(i+1),-286);
        centerText(dc,y+8,17,white,spec.title,-207);
        centerText(dc,y+10,15,muted,spec.goal,-39);
        int value=medals::progress(p,i);
        centerText(dc,y+4,13,shade,std::to_wstring(value)+L" / "+std::to_wstring(spec.target),105);
        box(dc,cx+69,cy+y+27,72,3,RGB(55,78,105));
        box(dc,cx+69,cy+y+27,72*value/spec.target,3,shade);
        centerText(dc,y+10,15,paid?muted:amber,L"+"+std::to_wstring(spec.coins),190);
        centerText(dc,y+10,15,shade,paid?L"已领取":ready?L"可领取":L"未达成",266);
    }
    std::wstring line=notice;
    if(line.empty() && career.error())line=L"存档无法写入，请检查游戏目录";
    if(line.empty())line=book.status[medalChoice]==medals::Ready?L"按 Enter 领取这份奖励":
        medalChoice==medals::Ace?L"从 V3.2 开始累计，包含精英机和护卫":L"两个模式共享进度，已领取的成就会留在收藏中";
    centerText(dc,219,15,cyan,line);
    centerText(dc,263,16,white,L"↑ ↓ 或 1 – 9 选择      Enter 领取      F 全部领取      Esc 返回");
}

void drawDrones(HDC dc){
    const auto& p=career.get();
    const auto& fleet=p.fleet;
    int cx=WIDTH/2,cy=HEIGHT/2,id=droneChoice;
    panel(dc,676,598,cyan);
    centerText(dc,-277,28,white,L"无人机编队",-201);
    centerText(dc,-268,18,amber,L"金币   "+std::to_wstring(p.gold),210);
    for(int i=0;i<2;++i){
        int n=fleet.slots[i],x=i?153:-153;
        box(dc,cx+x-146,cy-222,292,51,RGB(7,21,42));
        centerText(dc,-207,15,muted,i?L"02":L"01",x-119);
        if(n>=0)escort::icon(dc,n,cx+x-65,cy-197,1);
        centerText(dc,-210,19,n<0?muted:escort::colors[n],n<0?L"空闲机位":
            std::wstring(escort::names[n])+L"     Lv."+std::to_wstring(fleet.levels[n]),x+32);
    }
    for(int i=0;i<escort::Count;++i){
        int y=-154+i*64,lv=fleet.levels[i],price=fleet.cost(i);
        COLORREF c=escort::colors[i];
        box(dc,cx-300,cy+y,600,58,id==i?c:RGB(40,63,91));
        box(dc,cx-296,cy+y+1,595,56,id==i?RGB(22,59,87):RGB(10,25,47));
        centerText(dc,y+18,16,muted,std::to_wstring(i+1),-273);
        escort::icon(dc,i,cx-218,cy+y+29,2);
        centerText(dc,y+13,22,c,escort::names[i],-146);
        centerText(dc,y+18,16,white,escort::jobs[i],-80);
        centerText(dc,y+7,15,white,L"Lv."+std::to_wstring(lv)+L" / 5",7);
        for(int j=0;j<5;++j)box(dc,cx-33+j*16,cy+y+35,13,5,lv>j?c:RGB(55,80,111));
        centerText(dc,y+18,16,fleet.slotOf(i)<0?muted:c,fleet.slotOf(i)>=0?L"出战":lv?L"待命":L"未拥有",99);
        centerText(dc,y+18,16,amber,price?(std::wstring(lv?L"升级  ":L"购买  ")+std::to_wstring(price)):L"已满级",218);
    }
    static constexpr const wchar_t* desc[]={L"锁定最近目标直射，优先攻击首领",L"拦截战机周围 82 像素内的一枚敌弹",L"恢复 1 条生命，满血时保留治疗",L"发射追踪导弹，优先攻击首领，失去目标后重新锁定"};
    centerText(dc,118,18,escort::colors[id],desc[id]);
    auto stat=[&](int lv){
        int t=escort::interval(id,lv);
        std::wstring s=std::to_wstring(t)+L" ms";
        if(id==escort::Gun || id==escort::Rocket)
            s+=L"  /  伤害 "+std::to_wstring(id==escort::Rocket?lv+3:1+lv/3);
        return s;
    };
    int lv=fleet.levels[id];
    std::wstring line=lv?L"间隔 "+stat(lv):L"购入后    间隔 "+stat(1);
    if(lv && lv<escort::MaxLevel)line+=L"    →    "+stat(lv+1);
    centerText(dc,153,16,white,line);
    std::wstring msg=notice.empty()?L"新购自动填入空位，最多两架，不重复装备":notice;
    if(confirming)msg=L"花费 "+std::to_wstring(fleet.cost(id))+L" 金币？    Enter 确认    Esc 取消";
    centerText(dc,199,17,amber,msg);
    centerText(dc,251,16,white,L"↑ ↓ 或 1 - 4 选择      Enter 购买 / 升级      空格 出战 / 卸下      Esc 返回");
}

void drawTech(HDC dc){
    const auto& p=career.get();
    auto lv=p.research;
    auto value=tech::bonuses(lv);
    int cx=WIDTH/2,cy=HEIGHT/2;
    panel(dc,678,592,cyan);
    centerText(dc,-271,30,white,L"永久科技树",-207);
    centerText(dc,-264,20,amber,L"金币   "+std::to_wstring(p.gold),200);
    centerText(dc,-218,15,tech::fallback?amber:muted,
        tech::fallback?L"tech.cfg 缺失或格式错误，正在使用默认参数":L"全机型共享    /    无尽生存 + 剧情闯关    /    自动保存");
    for(int i=0;i<tech::Count;++i){
        auto& r=tech::rules[i];
        int y=-181+i*63, price=r.price(lv[i]);
        bool open=r.unlocked(lv),focus=i==node;
        COLORREF accent=open?(i%2?RGB(125,244,180):cyan):muted;
        if(r.parent>=0){
            int x=cx-314+5*i,top=cy-154+r.parent*63;
            box(dc,x,top,2,63*(i-r.parent),accent);
            box(dc,x,top,cx-270-x,2,accent);
            box(dc,x,cy+y+27,cx-270-x,2,accent);
        }
        box(dc,cx-270,cy+y,569,54,focus?accent:RGB(37,62,90));
        box(dc,cx-266,cy+y+1,564,52,focus?RGB(22,65,91):RGB(9,23,45));
        centerText(dc,y+15,17,accent,std::to_wstring(i+1),-242);
        centerText(dc,y+12,20,white,tech::titles[i],-166);
        centerText(dc,y+7,15,accent,L"Lv."+std::to_wstring(std::min(lv[i],r.maximum))+L" / "+std::to_wstring(r.maximum),-43);
        int w=98/r.maximum;
        for(int j=0;j<r.maximum;++j)box(dc,cx-92+w*j,cy+y+33,w-2,5,j<lv[i]?accent:RGB(54,81,111));
        centerText(dc,y+14,18,white,L"+"+std::to_wstring(value[i])+(i>=tech::Speed?L"%":L""),66);
        std::wstring status=!price?L"已满级":!open?std::wstring(tech::titles[r.parent])+L" Lv."+std::to_wstring(r.need):std::to_wstring(price)+L" 金币";
        centerText(dc,y+15,16,open?amber:muted,status,193);
    }
    const auto& r=tech::rules[node];
    int price=r.price(lv[node]);
    std::wstring unit=node>=tech::Speed?L"%":L"";
    std::wstring effect=std::wstring(tech::effects[node])+L"    +"+std::to_wstring(value[node])+unit;
    if(price)effect+=L"    →    +"+std::to_wstring(value[node]+r.value)+unit;
    centerText(dc,149,21,cyan,effect);
    std::wstring msg=notice;
    if(confirming)msg=L"花费 "+std::to_wstring(price)+L" 金币升级？  Enter 确认    Esc 取消";
    else if(msg.empty() && !r.unlocked(lv))msg=L"需要 "+std::wstring(tech::titles[r.parent])+L" 达到 Lv."+std::to_wstring(r.need);
    else if(msg.empty())msg=!price?L"已满级":price>p.gold?L"还差 "+std::to_wstring(price-p.gold)+L" 金币":L"按 Enter 查看升级确认";
    centerText(dc,192,17,amber,msg);
    centerText(dc,247,16,white,L"↑ ↓ 或 1 - 5 选择科技       Enter 升级       Esc 返回");
}

void drawShop(HDC dc){
    auto& p=career.get();
    int cx=WIDTH/2,cy=HEIGHT/2;
    bool fleet=product<MODEL_COUNT;
    centerText(dc,-289,30,white,L"补给商店");
    centerText(dc,-238,19,amber,L"可用金币    "+std::to_wstring(p.gold));
    for(int i=0;i<2;i++){
        int x=i ? 155 : -155;
        bool active=i==int(!fleet);
        box(dc,cx+x-150,cy-194,300,40,active ? cyan : RGB(21,42,69));
        centerText(dc,-188,19,active ? RGB(4,20,38) : muted,i ? L"永久强化" : L"战机与升级",x);
    }
    for(int i=0;i<(fleet ? MODEL_COUNT : 3);i++){
        int id=fleet ? i : i+MODEL_COUNT, y=-143+i*(fleet ? 51 : 99);
        bool focus=product==id;
        int price=p.cost(id),level=fleet ? p.rank[i] : p.boost[i];
        box(dc,cx-305,cy+y,610,fleet ? 47 : 92,focus ? RGB(23,66,93) : RGB(13,31,55));
        if(focus) box(dc,cx-305,cy+y,4,fleet ? 47 : 92,cyan);
        if(fleet) art::fleet.draw(dc,cx-277,cy+y+1,45,45,i);
        else art::icons.draw(dc,cx-279,cy+y+20,50,50,4+i);
        centerText(dc,y+9,19,white,fleet ? makeAircraft(Model(i))->name : upgradesForSale[i].title,-166);
        centerText(dc,y+11,16,muted,fleet && !level ? L"未解锁" : L"Lv."+std::to_wstring(level)+L" / "+std::to_wstring(fleet ? MAX_RANK : upgradesForSale[i].maximum),-40);
        centerText(dc,y+11,16,price>p.gold ? muted : amber,price ? std::wstring(fleet && !level ? L"解锁    " : L"升级    ")+std::to_wstring(price)+L" 金币" : L"已满级",175);
        if(!fleet)centerText(dc,y+51,16,cyan,upgradesForSale[i].text,-116);
    }
    centerText(dc,170,16,muted,fleet ? L"每升一级，本机主动技能冷却减少 5%，最高减少 20%" : L"所有战机共享，下一局出击时生效");
    std::wstring msg=confirming ? L"花费 "+std::to_wstring(p.cost(product))+L" 金币？  Enter 确认   Esc 取消" : notice;
    if(career.error()) msg=career.damaged()?L"存档异常，已保护原文件，无法保存":L"无法保存，请检查写入权限，购买未扣款";
    centerText(dc,214,18,amber,msg.empty()?L"按 Enter 查看购买确认":msg);
    centerText(dc,262,16,white,L"← → 切换分类      ↑ ↓ 选择      Enter 购买      Esc 返回");
}

void drawHangar(HDC dc){
    const Aircraft& a=*preview;
    int cx=WIDTH/2,cy=HEIGHT/2,index=int(a.model);
    const COLORREF accents[]={cyan,RGB(69,248,197),amber,RGB(255,105,128),RGB(179,242,86),RGB(206,150,255)};
    COLORREF color=accents[index];
    centerText(dc,-285,31,white,stages.active()?stages.current().name:L"无尽生存");
    centerText(dc,-239,15,muted,L"金币  "+std::to_wstring(career.get().gold)+L"      /      "+(career.get().rank[index] ? L"Lv."+std::to_wstring(career.get().rank[index]) : L"解锁需 "+std::to_wstring(unlockPrice[index])+L" 金币")+L"      /      T 补给商店     K 科技树   V 无人机   C 成就   I 仓库");
    box(dc,cx-319,cy-195,638,246,RGB(10,25,49));
    box(dc,cx-319,cy-195,638,3,color);
    for(int i=0;i<9;i++){
        box(dc,cx-295+25*i,cy-171,1,200,RGB(21,47,72));
        box(dc,cx-295,cy-171+25*i,201,1,RGB(21,47,72));
    }
    int lift=int(4*sin(skyMs/420.));
    fighter(dc,cx-195,cy-76+lift,8,color,index);
    centerText(dc,-176,32,white,a.name,17);
    centerText(dc,-162,17,color,a.role,125);
    centerText(dc,-115,17,white,L"生命  "+std::to_wstring(a.lives+career.get().boost[2]+tech::bonuses(career.get().research)[tech::Life])+L"      移速  "+
        std::to_wstring(a.speed)+L"      防线  "+std::to_wstring(a.tuning().defense),108);
    auto weapon=player.weapons().list()[a.weaponKey-'1'];
    centerText(dc,-79,17,weapon->color,L"初始武器     "+std::wstring(weapon->name),108);
    centerText(dc,-33,18,color,L"被动   /   "+std::wstring(a.ability),108);
    centerText(dc,1,16,white,a.description,108);
    for(int i=0;i<MODEL_COUNT;i++){
        int x=cx-270+i*108;
        static const auto models=[](){
            std::array<std::unique_ptr<Aircraft>,MODEL_COUNT> list;
            for(int j=0;j<MODEL_COUNT;j++) list[j]=makeAircraft(Model(j));
            return list;
        }();
        const auto& model=models[i];
        bool active=i==index;
        box(dc,x-48,cy+72,96,114,active ? color : RGB(36,58,84));
        box(dc,x-46,cy+74,92,110,active ? RGB(23,52,76) : RGB(11,27,48));
        if(!art::fleet.draw(dc,x-36,cy+79,72,72,i,career.get().rank[i]?255:105)) fighter(dc,x,cy+114,2,accents[i],i);
        centerText(dc,153,15,active ? color : white,std::wstring(career.get().rank[i]?L"":L"锁 ")+model->name,x-cx);
    }
    auto& d=modes[difficulty];
    centerText(dc,207,17,amber,L"↑ ↓  "+std::wstring(d.name)+L"      敌速 "+std::to_wstring(d.speed)+L"%      敌血 "+std::to_wstring(d.hp)+L"%      金币 "+std::to_wstring(d.coins)+L"%");
    if(d.inferno) centerText(dc,231,15,amber,L"三机开场   ·   追加瞄准弹   ·   首领持续增援");
    centerText(dc,256,17,white,L"← → 或 1 – 6 选机     ↑ ↓ 难度     Enter 出击或解锁     Esc 返回");
}

void drawMenu(HDC dc) {
    if (scene == Scene::Menu) {
        int cx = WIDTH/2, cy = HEIGHT/2;
        int lift=int(8*sin(skyMs/520.0));
        if(!art::launch.draw(dc,cx-68,cy-241+lift,430,430))
            fighter(dc,cx+150,cy-40,6,cyan);
        int left=cx-302;
        for(int i=0;i<3;i++) box(dc,left+12*i,cy-247,7,14,i==2 ? amber : cyan);
        centerText(dc,-251,15,cyan,L"O R B I T A L    /    V 3.4",-169);
        centerText(dc,-211,60,RGB(18,92,146),L"飞机大战",-184);
        centerText(dc,-216,60,white,L"飞机大战",-184);
        centerText(dc,-126,16,amber,L"最高 "+std::to_wstring(bestScore)+L"    金币 "+std::to_wstring(career.get().gold),-183);
        if(career.error())centerText(dc,-98,14,amber,L"进度无法保存，请检查存档",-183);
        const wchar_t* options[]={L"无尽生存",L"剧情闯关",L"设置",L"补给商店",L"排行榜",L"永久科技树   K",L"无人机编队   V",L"成就收藏   C",L"装备仓库   I",L"退出游戏"};
        for(int i=0;i<10;i++) {
            bool focus=selected==i;
            int y=-75+27*i;
            COLORREF ink=focus ? RGB(5,25,52) : white;
            box(dc,left,cy+y,235,25,focus ? cyan : RGB(15,34,62));
            box(dc,left,cy+y,3,25,focus ? white : RGB(43,97,141));
            centerText(dc,y+3,15,focus ? ink : muted,(i<9?L"0":L"")+std::to_wstring(i+1),-276);
            centerText(dc,y+1,17,ink,options[i],-187);
            if(focus) centerText(dc,y+1,21,ink,L"›",-91);
        }
        box(dc,0,cy+201,WIDTH,HEIGHT-cy-201,RGB(5,15,33));
        box(dc,left,cy+201,604,1,RGB(59,114,152));
        centerText(dc,219,16,white,L"↑ ↓ 选择     Enter 确认     H 敌机演示    B 首领演示    M 静音    F11 全屏");
        centerText(dc,257,14,cyan,L"1 - 5  切换武器      Tab  轮换      Shift  闪避      Q  清屏      E  护盾      空格  激光");
    } else if (scene == Scene::Settings) {
        panel(dc,490,594,cyan);
        centerText(dc,-277,28,white,L"声音与显示");
        const wchar_t* names[]={L"总音量",L"背景音乐",L"战斗音效"};
        for(int i=0;i<3;i++){
            int y=-224+49*i, x=WIDTH/2, top=HEIGHT/2+y;
            bool active=selected==i;
            COLORREF ink=active ? cyan : muted;
            box(dc,x-213,top,426,43,active ? RGB(18,65,87) : RGB(23,44,72));
            if(active) box(dc,x-213,top,3,43,cyan);
            centerText(dc,y+10,17,ink,names[i],-152);
            for(int k=0;k<20;k++) box(dc,x-92+k*11,top+15,8,13,
                5*k<audio.level(i) ? ink : RGB(52,79,108));
            centerText(dc,y+10,17,white,std::to_wstring(audio.level(i))+L"%",167);
        }
        menuRow(dc,3,-73,scrollStars ? L"滚动星空    开" : L"滚动星空    关");
        menuRow(dc,4,-25,showEffects ? L"粒子、爆炸与闪白    开" : L"粒子、爆炸与闪白    关");
        menuRow(dc,5,23,showDamage ? L"伤害数字    开" : L"伤害数字    关");
        menuRow(dc,6,71,shakeEnabled ? L"屏幕震动    开" : L"屏幕震动    关");
        menuRow(dc,7,119,settingsFromPause ? L"返回暂停界面" : L"返回主菜单");
        centerText(dc,192,16,amber,fx::writeError?L"显示设置未能保存":audio.status());
        centerText(dc,240,15,muted,L"↑ ↓ 选择    ← → 调音量    Enter 切换    Esc 返回");
    } else {
        panel(dc,390,510,cyan);
        centerText(dc,-226,28,white,L"本机排行榜");
        centerText(dc,-173,16,muted,L"已完成对局  /  前十名");
        if (ranking.empty()) centerText(dc,-12,18,white,L"完成第一局后，成绩会显示在这里");
        for (int i=0; i<int(ranking.size()); i++) {
            int y = HEIGHT/2 - 121 + i*30;
            SetTextColor(dc, i<3 ? amber : white);
            label(dc,WIDTH/2-109,y,L"# " + std::to_wstring(i+1));
            SetTextAlign(dc,TA_RIGHT);
            label(dc,WIDTH/2+109,y,std::to_wstring(ranking[i]) + L" 分");
            SetTextAlign(dc,TA_LEFT);
        }
        centerText(dc,200,16,cyan,L"Esc 返回主菜单");
    }
}

// 每个十六进制数代表一行九像素的小图标，从左到右读每一位。
void perkIcon(HDC dc, Perk p, int cx, int cy, COLORREF color) {
    static const int icons[PERK_COUNT][9] = {
        {0x010,0x038,0x07c,0x010,0x1d7,0x010,0x1d7,0x010,0x010},
        {0x010,0x092,0x054,0x038,0x1ef,0x038,0x054,0x092,0x010},
        {0x010,0x038,0x111,0x1bb,0x1ff,0x0fe,0x07c,0x038,0x010},
        {0x000,0x0c6,0x1ef,0x1ff,0x1ff,0x0fe,0x07c,0x038,0x010},
        {0x010,0x07c,0x1ff,0x111,0x139,0x092,0x082,0x044,0x038},
        {0x000,0x1c7,0x1c7,0x000,0x1c7,0x1c7,0x1c7,0x0fe,0x07c},
        {0x010,0x038,0x07c,0x07c,0x07c,0x07c,0x000,0x07c,0x07c},
        {0x018,0x030,0x060,0x0fc,0x018,0x030,0x060,0x040,0x080},
        {0x07c,0x082,0x139,0x151,0x139,0x115,0x139,0x082,0x07c}
    };
    for (int row=0; row<9; row++)
        for (int col=0; col<9; col++)
            if (icons[static_cast<int>(p)][row] & (256 >> col))
                box(dc,cx-23+5*col,cy-23+5*row,5,5,color);
}

void drawChoices(HDC dc) {
    centerText(dc,-239,17,amber,boss->name()+L"  Lv." + std::to_wstring(boss->rank()) +
               L"  已击破     +" + std::to_wstring(boss->points()) + L" 分");
    centerText(dc,-203,34,white,L"选择一项强化");
    centerText(dc,-148,16,muted,stages.active()?L"强化将保留至本次远征结束":L"本局持续生效    ·    原有技能包仍可拾取");
    for (int i=0; i<3; i++) {
        Perk p = offers[i];
        const auto& card = info(p);
        bool focus = i == choice;
        int off = (i-1)*222, x = WIDTH/2+off, y = focus ? -112 : -102;
        int top = HEIGHT/2 + y;
        COLORREF accent = focus ? cyan : RGB(148,177,222);
        box(dc,x-104,top,208,268,focus ? cyan : RGB(51,75,112));
        box(dc,x-102,top+2,204,264,focus ? RGB(17,51,77) : RGB(15,31,55));
        centerText(dc,y+12,17,accent,L"[ " + std::to_wstring(i+1) + L" ]",off);
        perkIcon(dc,p,x,top+75,accent);
        centerText(dc,y+112,24,white,card.name,off);
        centerText(dc,y+156,16,white,card.line1,off);
        centerText(dc,y+182,16,white,card.line2,off);
        int level = player.upgrades().level(p);
        std::wstring tag = level ? L"等级 " + std::to_wstring(level) + L" → " + std::to_wstring(level+1)
                                 : card.maxLevel==1 ? L"首次获得  ·  唯一" : L"首次获得  ·  可叠加";
        centerText(dc,y+226,15,accent,tag,off);
    }
    centerText(dc,206,17,white,L"1 / 2 / 3 直接选取      或      ← → 切换    Enter 确认");
    lootLine(dc,248);
}

void drawPause(HDC dc) {
    const auto& owned = player.upgrades();
    panel(dc,480,480,cyan);
    centerText(dc,-212,29,white,L"已暂停");
    centerText(dc,-160,17,cyan,std::wstring(player.aircraft().name)+L"    /    "+player.aircraft().ability+L"    /    本局强化");
    int row=0;
    for (int i=0; i<PERK_COUNT; i++) {
        Perk p = static_cast<Perk>(i);
        if (!owned.level(p)) continue;
        std::wstring line = std::wstring(info(p).name)+L"   Lv."+std::to_wstring(owned.level(p));
        if (p == Perk::Drain) line += L"    再击落 " + std::to_wstring(owned.killsToHeal()) + L" 架回血";
        if (p == Perk::Barrier) line += owned.barrierReady() ? L"    已就绪" :
            L"    充能 " + std::to_wstring(owned.rechargeSeconds()) + L" 秒";
        centerText(dc,-116+row*30,17,white,line);
        row++;
    }
    if (!row) centerText(dc,-12,17,muted,L"每击败一个 Boss，可选择一项强化");
    centerText(dc,184,17,cyan,L"P 继续    I 仓库    V 设置    Esc 退出游戏");
}

void drawOverlay(HDC dc) {
    if (scene == Scene::Countdown) {
        centerText(dc,66,16,white,L"WASD / 方向键移动    自动开火    P 暂停    F11 全屏");
        if(stages.active()){
            int span=std::min(220,(3000-remainingMs)/3);
            box(dc,WIDTH/2-span,HEIGHT/2-97,span*2,2,cyan);
            centerText(dc,106,17,amber,stages.current().hint);
        }
        centerText(dc,-80,20,cyan,stages.active()?stages.current().name:std::wstring(player.aircraft().name)+L"  ·  准备起飞");
        centerText(dc,-46,76,white,std::to_wstring((remainingMs+999)/1000));
    } else if (scene == Scene::Paused) {
        drawPause(dc);
    } else if (scene == Scene::Warning) {
        COLORREF alert = remainingMs % 600 < 300 ? RGB(255,121,83) : RGB(255,184,90);
        panel(dc,460,170,alert);
        centerText(dc,-62,30,alert,L"⚠  WARNING");
        centerText(dc,-9,23,white,boss->name()+L"  Lv." + std::to_wstring(boss->rank()) + L"  即将抵达");
        centerText(dc,40,15,muted,boss->hint());
    }
}

void drawResult(HDC dc) {
    panel(dc,440,436,cyan);
    centerText(dc,-188,27,white,std::wstring(player.aircraft().name)+L"    /    战斗结算");
    centerText(dc,-137,46,amber,std::to_wstring(score));
    centerText(dc,-66,16,cyan,stages.active()?std::wstring(stages.current().name)+L"    挑战失败":score > previousBest ? L"刷新历史最高分！" :
               L"历史最高分    " + std::to_wstring(bestScore));
    auto seconds = survivalMs/1000;
    centerText(dc,-14,18,white,L"存活时间    " + std::to_wstring(seconds/60) +
               L" 分 " + std::to_wstring(seconds%60) + L" 秒");
    centerText(dc,24,18,white,L"非精英  " + std::to_wstring(kills-eliteKills) +
        L"      精英机  " + std::to_wstring(eliteKills) + L"      Boss  " + std::to_wstring(bossKills));
    centerText(dc,65,17,cyan,std::wstring(mode().name)+L"   金币 +"+std::to_wstring(earnings.total)+L"（含结算 +"+std::to_wstring(earnings.bonus)+L"）   余额 "+std::to_wstring(career.get().gold));
    centerText(dc,104,16,amber,L"护卫击落 "+std::to_wstring(guardKills)+L"    漏敌 "+std::to_wstring(escaped)+L"    失守 "+std::to_wstring(breaches)+L" 次");
    if (saveFailed || rankingFailed || career.error()) centerText(dc,134,15,amber,L"部分成绩或金币未能保存");
    centerText(dc,169,16,cyan,L"R 重开   G 换机   C 成就   I 仓库   Esc 菜单");
}

void drawDemo(HDC dc) {
    const Profile& p = profiles[demoIndex];
    int cy = HEIGHT/2;
    box(dc,0,0,WIDTH,49,RGB(16,32,57));
    centerText(dc,9-cy,21,cyan,std::wstring(p.name) + L"    " + std::to_wstring(demoIndex+1)
        + L" / 7     解锁击落数 " + std::to_wstring(p.unlock));
    box(dc,0,HEIGHT-60,WIDTH,60,RGB(16,32,57));
    centerText(dc,cy-56,16,amber,p.behavior);
    centerText(dc,cy-28,14,white,L"← → 切换机型    A / D 移动靶机    Enter 重播    Esc 返回");
}

// 技能栏只读取状态，绘制次数不会影响冷却。
void drawSkillBar(HDC dc) {
    int y = HEIGHT - 37;
    int x = 10;
    int icon=5;
    for (const Skill* skill : player.skillBar()) {
        bool running = skill->active();
        COLORREF color = running ? amber : skill->ready() ? cyan : muted;
        box(dc,x,y,121,32,RGB(19,37,63));
        SetTextColor(dc,color);
        art::icons.draw(dc,x+1,y+3,21,21,icon++);
        label(dc,x+23,y+5,skill->title);
        std::wstring status = L"就绪";
        if (running) {
            int tenths = (skill->effectTime()+99)/100;
            status = std::to_wstring(tenths/10) + L"." + std::to_wstring(tenths%10) + L"s";
        } else if (!skill->ready()) {
            status = std::to_wstring((skill->remaining()+999)/1000) + L"s";
        }
        SetTextAlign(dc,TA_RIGHT);
        label(dc,x+115,y+5,status);
        SetTextAlign(dc,TA_LEFT);
        int width = 121*(skill->cooldownMs-skill->remaining())/skill->cooldownMs;
        if (width > 0) box(dc,x,y+28,width,3,color);
        x += 128;
    }
    SetTextColor(dc,muted);
    label(dc,x+1,y+7,L"P 暂停");
    SetTextColor(dc,white);
}
void drawWeapons(HDC dc) {
    const auto& arsenal=player.weapons();
    auto slots=arsenal.list();
    int y=HEIGHT-69, start=(WIDTH-700)/2;
    box(dc,0,y-2,WIDTH,71,RGB(7,16,34));
    for(int i=0;i<5;i++) {
        const Weapon& w=*slots[i];
        bool active=i==arsenal.selected();
        int x=start+i*124;
        COLORREF ink=active ? RGB(8,19,40) : w.color;
        box(dc,x,y,117,26,active ? w.color : RGB(22,36,60));
        if(active) box(dc,x+2,y+2,22,21,RGB(10,23,46));
        if(!art::icons.draw(dc,x+2,y+1,22,22,i)) for(int j=0;j<3;j++) {
            int len=i==3 ? 15 : i==4 ? 16-abs(j-1)*8 : 6;
            int px=x+7+(i==2 ? abs(j-1)*5 : i==0 ? j*3 : 0);
            box(dc,px,y+6+j*4,len,2,ink);
            if(i==1) box(dc,px+8,y+4+j*6,4,2,ink);
        }
        if(auto part=career.get().inventory.find(career.get().inventory.equipped[i]))
            box(dc,x+108,y+3,6,17,gradeColor[part->grade]);
        SetTextColor(dc,ink);
        label(dc,x+28,y+4,std::to_wstring(i+1)+L"  "+w.name);
        box(dc,x,y+24,117,2,RGB(48,62,81));
        box(dc,x,y+24,w.progress(117),2,ink);
    }
    SetTextColor(dc,defense==1 ? RGB(255,99,92) : cyan);
    label(dc,start+620,y+4,L"防线 "+std::to_wstring(defense)+L"/"+std::to_wstring(player.capacity()));
    if(alertMs>0 && scene==Scene::Playing){
        centerText(dc,HEIGHT/2-119,16,lostLife ? RGB(255,99,92) : amber,
            lostLife ? L"防线失守  生命 −1" : L"漏敌！防线 −1",WIDTH/2-92);
    }
    SetTextColor(dc,white);
}
