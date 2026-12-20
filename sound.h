#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

enum class Music { Menu, Flight, Boss, Sector1, Sector2, Sector3, Sector4, Sector5, Sector6, Sector7, Sector8, Silent };
enum class Sound { Gun, Shotgun, Missile, Beam, Rail, Dash, Clear, Shield, Laser,
    Explode, Heavy, Hurt, Warning, Enemy, Pickup, Upgrade, Click, Tick, Go, Defeat, Swap, Count };

class SoundManager {
    static constexpr int rate=32000, blockSize=512, effects=int(Sound::Count);
    using Clip=std::vector<short>;
    std::array<Clip,int(Music::Silent)> songs;
    std::array<Clip,effects> clips;
    Music current=Music::Silent;
    size_t cursor=0;
    // 每个声部独立读取一份共享的 PCM 数据。
    struct Voice { const Clip* clip=nullptr; size_t pos=0; };
    std::array<Voice,24> voices{};
    int next=0;
    std::array<int,3> volume{70,55,75};
    std::wstring settings;
    bool muted=false, complete=false, saved=true;
    HWAVEOUT device=nullptr;
    struct Block { WAVEHDR header{}; short data[blockSize]{}; };
    std::array<Block,4> blocks{};

    // 素材生成器输出标准 44 字节头的单声道 PCM WAV。
    static bool readWave(const std::wstring& path,Clip& clip) {
        FILE* f=_wfopen(path.c_str(),L"rb");
        if(!f) return false;
        unsigned char h[44]{};
        auto word=[&](int i){ return unsigned(h[i])+(unsigned(h[i+1])<<8); };
        auto dword=[&](int i){ return word(i)+(word(i+2)<<16); };
        bool ok=fread(h,1,44,f)==44 && !memcmp(h,"RIFF",4) && !memcmp(h+8,"WAVEfmt ",8)
            && dword(16)==16 && word(20)==1 && word(22)==1 && dword(24)==rate
            && word(32)==2 && word(34)==16 && !memcmp(h+36,"data",4);
        unsigned bytes=dword(40);
        ok=ok && bytes>0 && bytes%2==0 && bytes<=rate*2*180;
        if(ok) {
            clip.resize(bytes/2);
            ok=fread(clip.data(),1,bytes,f)==bytes;
        }
        fclose(f);
        if(!ok) clip.clear();
        return ok;
    }
    void save() {
        if(settings.empty()) return;
        FILE* f=_wfopen(settings.c_str(),L"w");
        saved=false;
        if(!f) return;
        int n=fprintf(f,"%d %d %d\n",volume[0],volume[1],volume[2]);
        saved=fclose(f)==0 && n>0;
    }
public:
    SoundManager()=default;
    SoundManager(const SoundManager&)=delete;
    SoundManager& operator=(const SoundManager&)=delete;
    ~SoundManager(){ close(); }

    bool load(const std::wstring& dir,const std::wstring& config) {
        settings=config;
        if(FILE* f=_wfopen(settings.c_str(),L"r")){
            int m,b,s;
            if(fscanf(f,"%4d %4d %4d",&m,&b,&s)==3 && m>=0 && m<=100 &&
               b>=0 && b<=100 && s>=0 && s<=100) volume={m,b,s};
            fclose(f);
        }
        const wchar_t* tracks[]={L"menu",L"flight",L"boss",L"sector1",L"sector2",L"sector3",L"sector4",L"sector5",L"sector6",L"sector7",L"sector8"};
        const wchar_t* sounds[]={L"gun",L"shotgun",L"missile",L"beam",L"rail",L"dash",
            L"clear",L"shield",L"laser",L"explode",L"heavy",L"hurt",L"warning",L"enemy",
            L"pickup",L"upgrade",L"click",L"tick",L"go",L"defeat",L"swap"};
        static_assert(sizeof(sounds)/sizeof(*sounds)==effects);
        complete=true;
        for(size_t i=0;i<songs.size();i++) complete &= readWave(dir+tracks[i]+L".wav",songs[i]);
        for(int i=0;i<effects;i++) complete &= readWave(dir+sounds[i]+L".wav",clips[i]);
        return complete;
    }
    bool open() {
        if(device) return true;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,rate,rate*2,2,16,0};
        if(waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){
            device=nullptr;
            return false;
        }
        for(auto& b:blocks){
            b.header={};
            b.header.lpData=reinterpret_cast<LPSTR>(b.data);
            b.header.dwBufferLength=sizeof(b.data);
            if(waveOutPrepareHeader(device,&b.header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
                close(); return false;
            }
        }
        return true;
    }
    void close() {
        if(!device) return;
        waveOutReset(device);
        for(auto& b:blocks) if(b.header.dwFlags & WHDR_PREPARED)
            waveOutUnprepareHeader(device,&b.header,sizeof(WAVEHDR));
        waveOutClose(device);
        device=nullptr;
    }
    int level(int index) const { return volume.at(index); }
    void adjust(int index,int delta){
        auto& value=volume.at(index);
        value=std::clamp(value+delta,0,100);
        save();
    }
    void toggleMute(){ muted=!muted; }
    bool isMuted() const { return muted; }
    const wchar_t* status() const {
        if(!saved) return L"音量未能保存，请检查目录写入权限";
        if(!device) return L"音频输出不可用，游戏将静音运行";
        if(!complete) return L"部分音频缺失，请检查 assets/audio";
        return muted ? L"已静音    M 恢复声音" : L"M 临时静音    音量自动保存";
    }
    void music(Music track){
        if(current==track) return;
        current=track;
        cursor=0;
    }
    void stopEffects(){ voices={}; }
    void play(Sound effect){
        const auto& clip=clips[int(effect)];
        if(clip.empty() || muted || !volume[0] || !volume[2]) return;
        // 同一时刻多架敌机开火或爆炸，合并同一批重复声音。
        for(const auto& v:voices) if(v.clip==&clip && v.pos==0) return;
        for(auto& v:voices) if(!v.clip){ v={&clip,0}; return; }
        voices[next]={&clip,0};
        next=(next+1)%voices.size();
    }
    void mix(short* out,int count,bool paused=false){
        if(paused){ std::fill_n(out,count,0); return; }
        const Clip* song=current==Music::Silent ? nullptr : &songs[int(current)];
        float master=muted ? 0.f : volume[0]/100.f;
        float bg=master*volume[1]/100.f, fx=master*volume[2]/100.f;
        for(int i=0;i<count;i++){
            float sample=0;
            if(song && !song->empty()){
                sample=(*song)[cursor++]*bg;
                if(cursor==song->size()) cursor=0;
            }
            for(auto& v:voices) if(v.clip){
                sample+=(*v.clip)[v.pos++]*fx;
                if(v.pos==v.clip->size()) v.clip=nullptr;
            }
            out[i]=short(std::clamp(sample,-32768.f,32767.f));
        }
    }
    // 在游戏线程交还空闲块。驱动仍在播放的缓冲区绝不能改写。
    void pump(bool paused){
        if(!device) return;
        for(auto& b:blocks) if(!(b.header.dwFlags & WHDR_INQUEUE)){
            mix(b.data,blockSize,paused);
            if(waveOutWrite(device,&b.header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
                close(); return;
            }
        }
    }
};
inline SoundManager audio;
