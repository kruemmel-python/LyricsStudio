#pragma once
#include "cinema.hpp"
#include <cstdint>

namespace kg {
// Interleaved 48 kHz stereo. Address samples from the project clock so
// scrubbing, preview and export always start at the same point in a take.
class CinemaSounds {
    struct Frame {int16_t l,r;};
    using Clip=std::vector<Frame>;
    std::vector<std::pair<Fx,const Clip*>> effects;
    const Clip *storm{},*fire{};
    static Clip Load(const wchar_t* name,size_t count){
        static_assert(sizeof(Frame)==4);
        std::ifstream input(fs::path(ExeDirectory())/L"assets"/name,std::ios::binary);
        Clip data(count);
        if(!input.read(reinterpret_cast<char*>(data.data()),std::streamsize(count*sizeof(Frame))))
            throw std::runtime_error("Atmosphaerenklang fehlt: "+WideToUtf8(name));
        return data;
    }
public:
    explicit CinemaSounds(const Cinema& c){
        if(c.layers[CryingChild].enabled){
            static const auto clip=Load(L"CryingChild.pcm",614400);
            effects.emplace_back(CryingChild,&clip);
        }
        if(c.layers[WolfHowl].enabled){
            static const auto clip=Load(L"WolfHowl.pcm",410880);
            effects.emplace_back(WolfHowl,&clip);
        }
        if(c.layers[ClownTune].enabled){
            static const auto clip=Load(L"ClownTune.pcm",708480);
            effects.emplace_back(ClownTune,&clip);
        }
        if(c.layers[Laughter].enabled){
            static const auto clip=Load(L"Laughter.pcm",364800);
            effects.emplace_back(Laughter,&clip);
        }
        if(c.layers[Thunder].enabled){
            static const auto clip=Load(L"Thunder.pcm",48000*138/10);
            storm=&clip;
        }
        if(c.layers[Crackle].enabled){
            static const auto clip=Load(L"Fire.pcm",48000*21);
            fire=&clip;
        }
    }
    void Mix(const Cinema& c,double t,const float (&weights)[FxCount],float& left,float& right)const{
        const float thunderWeight=weights[Thunder],fireWeight=weights[Crackle];
        auto add=[&](Frame sample,float gain){
            left+=sample.l*(gain/32768.f);
            right+=sample.r*(gain/32768.f);
        };
        for(const auto& [id,clip]:effects){
            if(weights[id]<=0)continue;
            const auto& layer=c.layers[id];
            const double local=t-layer.start;
            if(local<0)continue;
            size_t pos=size_t(std::llround(local*48000));
            if(layer.loop)pos%=clip->size();
            if(pos>=clip->size())continue;
            add((*clip)[pos],weights[id]);
        }
        if(fire && fireWeight>0){
            const auto& l=c.layers[Crackle];
            double local=t-l.start;
            if(local>=0){
                const auto n=size_t(std::llround(local*48000))%fire->size();
                add((*fire)[n],fireWeight*Clamp01(float(local*50)));
            }
        }
        if(!storm||thunderWeight<=0)return;
        const auto& flash=c.layers[Lightning];
        const auto& layer=c.layers[Thunder];
        const auto& timing=flash.enabled?flash:layer;
        const double elapsed=t-timing.start;
        if(elapsed<0)return;
        // A faster flash rate triggers more strikes without speeding up
        // the sound. Earlier rolls may continue under subsequent strikes.
        const double period=5.7/timing.speed;
        constexpr double rates[]={1.,.945,1.04,.98};
        constexpr float levels[]={1,.84f,.92f,.77f};
        for(int strike=int(elapsed/period);strike>=0;--strike){
            const double onset=strike*period;
            const double age=elapsed-onset;
            if(age>double(storm->size())/(48000*.945) || timing.start+onset<layer.start-.00001)break;
            if(timing.end>0 && timing.start+onset>=timing.end)continue;
            const double at=age*48000*rates[strike%4];
            const size_t n=size_t(at);
            if(n+1>=storm->size())continue;
            const float f=float(at-double(n)),gain=thunderWeight*levels[strike%4];
            add((*storm)[n],gain*(1-f));add((*storm)[n+1],gain*f);
        }
    }
};
}
