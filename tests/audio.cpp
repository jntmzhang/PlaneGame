#include "../window.h"
#include <cassert>
bool noInput(int){return false;}
#define key noInput
#define main gameEntry
#include "../main.cpp"
#undef main
#undef key

using Samples=std::vector<short>;
Samples renderSound(SoundManager& manager,int count,bool paused=false) {
    Samples output(count);
    manager.mix(output.data(),count,paused);
    return output;
}
bool quiet(const Samples& data) {
    return std::all_of(data.begin(),data.end(),[](short x){return x==0;});
}
int main(){
    wchar_t temp[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp) && GetTempFileNameW(temp,L"snd",0,file));
    const auto dir=L"assets\\audio\\";
    assert(audio.load(dir,file));
    assert(audio.level(0)==70 && audio.level(1)==55);
    for(int i=0;i<int(Sound::Count);i++){
        audio.stopEffects(); audio.play(Sound(i));
        assert(!quiet(renderSound(audio,3200)));
    }
    audio.stopEffects();
    for(auto m:{Music::Menu,Music::Flight,Music::Boss}){
        audio.music(m);
        auto first=renderSound(audio,1024);
        assert(!quiet(first));
        audio.music(m);
        auto second=renderSound(audio,1024);
        assert(first!=second);
        audio.music(Music::Silent); audio.music(m);
        assert(quiet(renderSound(audio,2048,true)));
        assert(renderSound(audio,1024)==first);
    }
    // Boss 配乐 150 BPM、64 拍，共 819200 个采样点。
    audio.music(Music::Silent); audio.music(Music::Boss);
    auto loop=renderSound(audio,819200);
    assert(loop==renderSound(audio,819200));
    audio.adjust(1,-100); assert(quiet(renderSound(audio,400)));
    audio.play(Sound::Gun);
    auto shot=renderSound(audio,1024);
    assert(!quiet(shot));
    audio.stopEffects(); audio.play(Sound::Gun); audio.play(Sound::Gun);
    assert(shot==renderSound(audio,1024));
    audio.stopEffects(); audio.play(Sound::Gun); audio.play(Sound::Explode);
    assert(shot!=renderSound(audio,1024));
    audio.adjust(2,-100); assert(quiet(renderSound(audio,256)));
    audio.adjust(1,150);audio.adjust(2,80);
    onKey('M'); assert(quiet(renderSound(audio,256)));onKey('M');
    selected=2;onKey(VK_RETURN);assert(scene==Scene::Settings);
    onKey(VK_LEFT);assert(audio.level(0)==65);
    SoundManager another;
    assert(another.load(dir,file));
    assert(another.level(0)==65 && another.level(1)==100 && another.level(2)==80);
    DeleteFileW(file);
    onKey(VK_ESCAPE); assert(sceneMusic()==Music::Menu);
    restart();assert(sceneMusic()==Music::Flight);
    onKey('P');onKey('V');int ms=remainingMs;
    update(2000);assert(remainingMs==ms && sceneMusic()==Music::Flight);
    onKey(VK_ESCAPE);assert(scene==Scene::Paused);
    onKey('P');update(3000);assert(scene==Scene::Playing);
    kills=30;startBoss();assert(sceneMusic()==Music::Boss);
    scene=Scene::Result;assert(sceneMusic()==Music::Silent);
    puts("Audio tests passed");
}
