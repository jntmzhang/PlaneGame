#pragma once
#include <array>
#include <string>
#include <sstream>
#include <cstdio>
#include <algorithm>

// 顺序也是存档中的槽位。配置文件通过 ID 映射，调换行序不会改变已购项目。
namespace tech {
enum Id { Attack, Life, Speed, Critical, Skill, Count };
using Levels = std::array<int,Count>;
inline constexpr const char* ids[]={"attack","life","speed","critical","skill"};
inline constexpr const wchar_t* titles[]={L"弹头强化",L"机体扩容",L"高速供弹",L"精密瞄准",L"技能增幅"};
inline constexpr const wchar_t* effects[]={L"基础火力",L"初始生命与上限",L"射击频率",L"双倍暴击率",L"冷却缩短与护盾延长"};
struct Rule {
    int maximum,base,step,value,parent,need;
    int price(int level) const {return level>=maximum ? 0 : base+level*step;}
    bool unlocked(const Levels& lv) const {return parent<0 || lv[parent]>=need;}
};
using Rules = std::array<Rule,Count>;
inline constexpr Rules defaults{{
    {3,160,180,1,-1,0},{3,200,200,1,-1,0},{5,100,100,6,-1,0},
    {5,140,110,4,Attack,1},{5,150,120,4,Life,1}
}};
inline Rules rules=defaults;
inline bool fallback=false;
inline int idOf(const std::string& s){
    for(int i=0;i<Count;++i) if(s==ids[i])return i;
    return -1;
}
inline bool parse(std::istream& input, Rules& result){
    Rules next{};
    std::string line;
    while(std::getline(input,line)){
        if(line.compare(0,3,"\xEF\xBB\xBF")==0)line.erase(0,3);
        std::istringstream row(line.substr(0,line.find('#')));
        std::string id,parent,extra;
        if(!(row>>id))continue;
        int i=idOf(id);
        if(i<0 || next[i].maximum)return false;
        Rule& r=next[i];
        if(!(row>>r.maximum>>r.base>>r.step>>r.value>>parent>>r.need) || (row>>extra))return false;
        r.parent=idOf(parent);
        // 仅允许依赖编号更小的节点，避免循环。效果上限保护战斗数值和 HUD。
        constexpr int cap[]={10,3,100,40,50};
        if(r.maximum<1 || r.maximum>10 || r.base<1 || r.base>100000 ||
           r.step<0 || r.step>100000 || r.value<1 || r.value>cap[i]/r.maximum ||
           (parent=="-" ? r.need!=0 : r.parent<0 || r.parent>=i || r.need<1))return false;
    }
    for(const auto& r:next)
        if(!r.maximum || (r.parent>=0 && r.need>next[r.parent].maximum))return false;
    result=next;
    return true;
}
inline void load(const std::wstring& path){
    rules=defaults;
    fallback=true;
    FILE* f=_wfopen(path.c_str(),L"rb");
    if(!f)return;
    char buf[8192];
    size_t n=fread(buf,1,sizeof(buf),f);
    bool ok=!ferror(f) && n<sizeof(buf);
    fclose(f);
    std::istringstream input(std::string(buf,n));
    if(ok && parse(input,rules))fallback=false;
}
inline Levels bonuses(const Levels& lv){
    Levels out{};
    for(int i=0;i<Count;++i)out[i]=std::min(lv[i],rules[i].maximum)*rules[i].value;
    return out;
}
}
