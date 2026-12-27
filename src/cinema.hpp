#pragma once
#include "common.hpp"
#include <array>
#include <cmath>
#include <map>

namespace kg {
// Stable indices mirror the parameter table in cinema.hlsl.
enum Fx : size_t {
    Grade, Golden, Night, Bloom, Flare, Grain, Scope, Focus, Stabilize, Ramp,
    Fire, Fog, Rain, Snow, Lightning, Dust, Ash, Rays, Space, Shock, Flies, Petals,
    Glitter, Vignette, Mono, Vivid, Mirror, Fade, Shake, Zoom, Glitch, Neon, Leaves, Raven, KrEmblem,
    Eq, Bass, Hall, Compress, Normalize, Wind, RainSound, Thunder, Crackle, Whoosh,
    CryingChild, WolfHowl, ClownTune, Laughter,
    Track1, Track2, Track3, FxCount
};
inline constexpr const wchar_t* fxNames[]={
    L"Filmfarben · Teal & Orange",L"Golden Hour",L"Tag zu Nacht",L"Bloom · Lichtschein",
    L"Lens Flares",L"Filmkorn",L"Kinobalken · 2,39:1",L"Schärfezone",L"Stabilisierung",L"Speed Ramp",
    L"Feuer & Funken",L"Volumennebel",L"Regen",L"Schnee",L"Blitz & Aufhellung",
    L"Magischer Staub",L"Asche & Glut",L"Lichtstrahlen",L"Kosmische Energie",L"Schockwelle",
    L"Glühwürmchen",L"Rosenblätter",L"Glitzer",L"Vignette",L"Schwarzweiß",L"Lebendig",
    L"Spiegeln",L"Ein- / Ausblenden",L"Kamerastoß",L"Zoomfahrt",L"Glitch",L"Neon",L"Herbstlaub",
    L"Rabenbund · 3D-Emblem", L"KR-Emblem",
    L"Ton · Equalizer",L"Ton · Bass",L"Ton · Raumhall",L"Ton · Kompressor",L"Ton · Lautheitsausgleich",
    L"Atmosphäre · Wind",L"Atmosphäre · Regen",L"Atmosphäre · Donner",L"Atmosphäre · Feuer",L"Übergang · Rauschen",
    L"Effekt · Weinendes Kind", L"Effekt · Wolfsheulen", L"Effekt · Clownsmelodie", L"Effekt · Lachen",
    L"Soundspur 1",L"Soundspur 2",L"Soundspur 3"
};
static_assert(std::size(fxNames)==FxCount);
enum Cue : size_t { BassHit, Kick, Chorus, Quiet, Solo, Drop, Build, Outro, CueCount };
inline constexpr const wchar_t* cueNames[]={
    L"Bass → Kamerastoß",L"Kick → Zoom",L"Refrain → Licht & Farbe",L"Ruhe → Fahrt & Nebel",
    L"Instrumental / Solo → Funken",L"Drop → Welle & Licht",L"Aufbau → Partikel",L"Outro → Ausklang"
};
struct MusicFrame {
    float bass{},kick{},chorus{},quiet{},solo{},drop{},build{},outro{},power{};
};
enum class EmblemStyle { Coin, Liquid, Forge, Ravens, Wall, Assemble, Runes };
inline constexpr const wchar_t* emblemNames[]={
    L"Münzflug · Original", L"Flüssiges Gold", L"Lavaschmiede", L"Zwei Raben",
    L"Steinwand", L"Goldsplitter · Aufbau", L"Brennender Runenkreis"
};
struct Layer {
    EmblemStyle style{};
    bool enabled{},reactive{};
    float strength{.62f},opacity{1},speed{1},scale{1};
    COLORREF color{RGB(255,255,255)};
    double start{},end{},fadeIn{},fadeOut{};
    std::map<int,float> keys;
    fs::path file;
    bool loop{};
    void MoveEmblem(double to,double duration){
        const int offset=int(std::lround((to-start)*30));
        if(offset&&!keys.empty()){
            std::map<int,float> moved;
            for(auto [at,value]:keys)moved[at+offset]=value;
            keys.swap(moved);
        }
        if(end>start)end=std::min(duration,to+(end-start));
        start=to;
    }
    float Weight(double t,double duration,float power=0) const {
        const double finish=end>0?std::min(end,duration):duration;
        if(!enabled || t<start || t>=finish) return 0;
        float value=strength;
        if(!keys.empty()){
            const double n=t*30;
            const auto upper=keys.upper_bound(int(n));
            if(upper==keys.begin()) value=upper->second;
            else if(upper==keys.end()) value=keys.rbegin()->second;
            else {
                const auto lower=std::prev(upper);
                value=std::lerp(lower->second,upper->second,float((n-lower->first)/(upper->first-lower->first)));
            }
        }
        if(fadeIn>0) value*=Clamp01(float((t-start)/fadeIn));
        if(fadeOut>0) value*=Clamp01(float((finish-t)/fadeOut));
        return Clamp01(value*opacity*(reactive?.32f+.68f*power:1.f));
    }
};
inline constexpr const wchar_t* cinemaNames[]={
    L"Dark Fantasy",L"Epic Hollywood",L"Viking Legends",L"Cyberpunk",L"Romantic Dream",
    L"Apocalypse",L"Gothic Night",L"Cosmic Journey",L"Heavy Metal",L"Angelic Light"
};
struct Cinema {
    std::array<Layer,FxCount> layers{};
    // Slot zero stays in layers for compatibility with the original single placement.
    std::array<std::vector<Layer>,2> extraEmblems;
    static bool IsEmblem(size_t id){return id==Raven||id==KrEmblem;}
    size_t Slots(size_t id)const{return IsEmblem(id)?1+extraEmblems[id-Raven].size():1;}
    Layer& Slot(size_t id,size_t n){return n?extraEmblems[id-Raven].at(n-1):layers[id];}
    const Layer& Slot(size_t id,size_t n)const{return n?extraEmblems[id-Raven].at(n-1):layers[id];}
    bool Enabled(size_t id)const{
        for(size_t n=0;n<Slots(id);++n)if(Slot(id,n).enabled)return true;
        return false;
    }
    // A later start replaces the earlier animation, even after its own end.
    const Layer* EmblemAt(size_t id,double t)const{
        const Layer* chosen=nullptr;
        for(size_t n=0;n<Slots(id);++n){
            const auto& e=Slot(id,n);
            if(e.enabled&&e.start<=t&&(!chosen||e.start>=chosen->start))chosen=&e;
        }
        return chosen;
    }
    size_t AddEmblem(size_t id,size_t source,double time,double duration){
        auto copy=Slot(id,source);
        copy.MoveEmblem(time,duration);
        copy.enabled=true;
        if(Slots(id)==1&&!layers[id].enabled){layers[id]=std::move(copy);return 0;}
        auto& list=extraEmblems[id-Raven];
        list.push_back(std::move(copy));
        return list.size();
    }
    void RemoveEmblem(size_t id,size_t slot){
        auto& list=extraEmblems[id-Raven];
        if(list.empty()){layers[id]=Layer{};layers[id].strength=1;return;}
        if(!slot)layers[id]=std::move(list.front());
        list.erase(list.begin()+(slot?slot-1:0));
    }
    std::array<bool,CueCount> cues{};
    int gainDb{};
    bool mute{};
    float eqLow{},eqMid{},eqHigh{},focusX{.5f},focusY{.5f};
    // Output timeline in seconds. Boundaries include cuts for synchronized sound.
    struct Section {double start,end;int type;};
    std::vector<Section> sections;
    std::vector<double> cuts;
    bool Active() const {
        return gainDb!=0 || mute || Enabled(Raven) || Enabled(KrEmblem) || std::any_of(layers.begin(),layers.end(),[](auto& l){return l.enabled;}) ||
               std::any_of(cues.begin(),cues.end(),[](bool b){return b;});
    }
    bool AddsAudio() const {
        return std::any_of(layers.begin()+Wind,layers.end(),[](auto& l){return l.enabled;});
    }
    Cinema(){layers[KrEmblem].strength=layers[Raven].strength=1;layers[Scope].strength=1;layers[Fade].strength=1;layers[Mirror].strength=1;layers[Mono].strength=1;}
    void Toggle(Fx i){layers[i].enabled=!layers[i].enabled;}
    void Preset(int index,bool additive=false){
        if(!additive){
            extraEmblems={};
            for(size_t i=0;i<Eq;++i) layers[i]=Layer{};
            layers[KrEmblem].strength=layers[Raven].strength=layers[Scope].strength=layers[Mirror].strength=layers[Mono].strength=layers[Fade].strength=1;
        }
        auto on=[&](Fx fx,float amount){
            auto& e=layers[fx];e.enabled=true;e.strength=amount;
        };
        switch(index){
        case 0:on(Fog,.63f);on(Ash,.64f);on(Night,.63f);on(Rays,.42f);on(Vignette,.5f);break;
        case 1:on(Grade,.84f);on(Rays,.4f);on(Bloom,.38f);on(Scope,1);on(Flare,.24f);break;
        case 2:on(Snow,.8f);on(Ash,.38f);on(Fire,.45f);on(Night,.34f);on(Rays,.55f);break;
        case 3:on(Neon,.85f);on(Rain,.7f);on(Glitch,.38f);on(Flare,.6f);on(Bloom,.36f);break;
        case 4:on(Golden,.62f);on(Glitter,.46f);on(Petals,.84f);on(Bloom,.45f);break;
        case 5:on(Fog,.57f);on(Fire,.93f);on(Ash,.92f);on(Lightning,.6f);on(Grade,.5f);break;
        case 6:on(Night,.78f);on(Fog,.8f);on(Grain,.44f);on(Vignette,.72f);on(Flies,.34f);break;
        case 7:on(Space,.83f);on(Dust,.75f);on(Zoom,.45f);on(Shock,.35f);break;
        case 8:on(Fire,.85f);on(Ash,.94f);on(Shake,.45f);on(Vivid,.82f);on(Grade,.62f);break;
        case 9:on(Rays,.85f);on(Dust,.58f);on(Bloom,.65f);on(Flare,.33f);break;
        }
    }
};

// A hard foreground matte, independent of all color and light calculations.
// Keep chroma rows aligned in the 4:2:0 output. Fade controls reveal height.
inline int MatteHeight(const Cinema& c,int width,int height,double time,double duration,float power){
    const auto& layer=c.layers[Scope];
    const double full=std::max(0.,(height-width/2.39)*.5);
    const double amount=layer.Weight(time,duration,power)*layer.scale;
    return std::max(0,std::min(int(std::lround(full*amount/2))*2,(height/5)*2));
}
inline void ForegroundMatte(std::vector<BYTE>& bgra,int width,int height,int bars){
    if(!bars)return;
    const size_t bytes=size_t(width)*4*bars;
    memset(bgra.data(),0,bytes);
    for(size_t i=3;i<bytes;i+=4)bgra[i]=255;
    memcpy(bgra.data()+size_t(height-bars)*width*4,bgra.data(),bytes);
}

// The ramp accelerates back to its exit marker. Integrating a positive
// velocity and normalizing the interval keeps audio and video on one clock.
inline std::vector<double> CinemaClock(const Cinema& c,int frames){
    std::vector<double> at(size_t(frames)+1);
    for(int i=0;i<=frames;++i) at[i]=i;
    const auto& r=c.layers[Ramp];
    if(!r.enabled) return at;
    const int first=std::clamp(int(r.start*30),0,frames);
    const int last=r.end>0?std::min(frames,int(r.end*30)):frames;
    if(last<=first+1) return at;
    for(int i=first;i<last;++i){
        double u=(i-first+.5)/(last-first);
        double velocity=1-.86*r.Weight((i+.5)/30.,frames/30.,1)*sin(6.28318530718*u*std::max(1,int(std::round(r.speed))));
        at[i+1]=at[i]+velocity;
    }
    const double factor=(last-first)/(at[last]-first);
    for(int i=first+1;i<=last;++i) at[i]=first+(at[i]-first)*factor;
    at[last]=last;
    return at;
}
} // namespace kg
