#pragma once
#include "movie_pipe.hpp"
#include "cinema_sounds.hpp"
#include <deque>
#include <memory>

namespace kg {
using SoundBlock=std::array<short,3200>;
struct Stereo {float l{},r{};};
inline std::wstring MediaInput(const fs::path& path){return L" -i \""+path.wstring()+L"\" ";}
inline std::wstring MovieInput(const MovieEdit& m,int start){
    return L" -ss "+m.Seek(start)+L" -t "+m.InputLength(start)+MediaInput(m.path);
}
inline std::wstring Seconds(double s){return std::to_wstring(std::max(0.,s));}

class CinemaAudio {
    const Cinema& c;
    CinemaSounds sounds;
    std::stop_token stop;
    double duration;
    MoviePipe main;
    bool source{},eof{};
    struct Extra { MoviePipe pipe;bool started{},eof{};SoundBlock block{}; };
    std::array<Extra,3> extra{};
    std::deque<Stereo> samples;
    int64_t offset{};
    float low{},mid{},avg{},bassAvg{},midAvg{},slow{},lastDrop{-10},norm{1},env{};
    MusicFrame state{};
    float wind{},rain{},eqLow[2]{},eqHigh[2]{};
    std::vector<float> reverb=std::vector<float>(48000);
    int delay{};
    static float Noise(uint32_t seed){
        seed^=seed>>16;seed*=0x7feb352d;seed^=seed>>15;seed*=0x846ca68b;seed^=seed>>16;
        return float(seed&0xffffff)/8388608-1;
    }
    MusicFrame Detect(const std::array<Stereo,1600>& input,double time){
        float e=0,b=0,m=0;
        for(auto pair:input){
            float v=.5f*(pair.l+pair.r);
            low+=.015f*(v-low);mid+=.26f*(v-mid);
            e+=v*v;b+=low*low;m+=(mid-low)*(mid-low);
        }
        e=std::sqrt(e/1600);b=std::sqrt(b/1600);m=std::sqrt(m/1600);
        const float transient=Clamp01((b-1.42f*bassAvg)*14);
        state.bass=std::max(transient,.72f*state.bass);
        state.kick=std::max(.79f*state.kick,Clamp01((e-avg*1.35f)*9+transient*.44f));
        if(e>std::max(.095f,avg*2.15f) && b>.025f && time-lastDrop>1.7 && time>.3) lastDrop=float(time);
        state.drop=Clamp01(1-float(time-lastDrop)*1.62f);
        avg+=.083f*(e-avg);slow+=.011f*(e-slow);bassAvg+=.18f*(b-bassAvg);midAvg+=.043f*(m-midAvg);
        state.power=Clamp01(avg*4.8f+state.kick*.65f);
        state.quiet=1-Clamp01(avg*14);
        state.build=Clamp01((avg-slow)*10);
        state.chorus=Clamp01((avg-.095f)*6);
        state.solo=Clamp01((midAvg-.09f)*10)*(1-Clamp01(bassAvg*6));
        state.outro=Clamp01(1-float((duration-time)/std::min(duration*.16,7.)));
        for(auto& sec:c.sections)if(time>=sec.start && time<sec.end){
            // SongSectionType from the existing TATARUS analysis
            state.chorus=sec.type==3?1.f:0.f;
            state.solo=sec.type==5?1.f:0.f;
            if(sec.type==2) state.build=Clamp01(float((time-sec.start)/(sec.end-sec.start)));
            if(sec.type==6) state.outro=std::max(state.outro,float((time-sec.start)/(sec.end-sec.start)));
            break;
        }
        if(!source)state={};
        return state;
    }
    void ReadExtra(int frame){
        for(size_t n=0;n<extra.size();++n){
            auto& x=extra[n]; auto& layer=c.layers[n+Track1];
            x.block.fill(0);
            if(!layer.enabled||frame<int(std::round(layer.start*30))||x.eof||
               (layer.end>0 && frame>=int(std::round(layer.end*30))))continue;
            if(!x.started){
                const std::wstring loop=layer.loop?L" -stream_loop -1 ":L" ";
                if(!fs::is_regular_file(layer.file) || !x.pipe.Start(L"-loglevel error"+loop+
                    L"-ss "+Seconds((frame/30.-layer.start)*layer.speed)+MediaInput(layer.file)+
                    L"-vn -af aresample=48000,asetrate="+std::to_wstring(int(48000*layer.speed))+
                    L",aresample=48000 -ac 2 -f s16le pipe:1")) throw std::runtime_error("Soundspur fehlt oder ist gesperrt.");
            }
            auto got=x.pipe.Read(x.block.data(),sizeof(SoundBlock),stop);
            if(!got&&!x.started&&!stop.stop_requested()&&frame<=int(layer.start*30)+1)
                throw std::runtime_error("Soundspur nicht lesbar.");
            x.started=true;x.eof=got<sizeof(SoundBlock);
        }
    }
public:
    CinemaAudio(const VideoExportJob& job,double length,int first,std::stop_token token)
        :c(job.cinema),sounds(c),stop(token),duration(length),offset(int64_t(first)*1600){
        auto& m=job.movie;
        source=m.path.empty()||m.audio;
        if(!source)return;
        auto input=m.path.empty()?L" -ss "+Seconds(first/30.)+MediaInput(job.audioPath):MovieInput(m,first);
        auto filter=m.path.empty()?L"aresample=48000":m.Filter(true,first,false);
        if(!main.Start(L"-loglevel error"+input+L"-map 0:a:0 -af \""+filter+
            L"\" -ar 48000 -ac 2 -f s16le pipe:1"))throw std::runtime_error("FFmpeg-Audiodecoder fehlt.");
    }
    MusicFrame Frame(int frame,const std::vector<double>& clock,SoundBlock& out){
        const double begin=clock[frame]*1600,end=clock[frame+1]*1600,t=frame/30.;
        while(!samples.empty()&&offset<int64_t(begin)){samples.pop_front();++offset;}
        while(offset+int64_t(samples.size())<=int64_t(end)+1){
            SoundBlock block{};
            if(source && !eof){
                auto got=main.Read(block.data(),sizeof(block),stop);
                if(!got && offset==0 && samples.empty() && !stop.stop_requested())throw std::runtime_error("Keine Audiodaten.");
                if(got<sizeof(block))eof=true;
            }
            for(size_t k=0;k<block.size();k+=2)samples.push_back({block[k]/32768.f,block[k+1]/32768.f});
        }
        std::array<Stereo,1600> in{};
        for(int i=0;i<1600;++i){
            const double index=std::max(0.,std::lerp(begin,end,i/1600.)-double(offset));
            const Stereo a=samples[size_t(index)],b=samples[size_t(index)+1];
            const float f=float(index-floor(index));
            in[i]={std::lerp(a.l,b.l,f),std::lerp(a.r,b.r,f)};
        }
        auto beat=Detect(in,t);
        ReadExtra(frame);
        float w[FxCount]{};
        for(size_t i=Eq;i<FxCount;++i)w[i]=c.layers[i].Weight(t,duration,beat.power);
        const auto& fade=c.layers[Fade];
        const float mix=fade.Weight(t,duration,beat.power)*(1-Clamp01(float(std::min(t-fade.start,
            (fade.end>0?fade.end:duration)-t))/fade.scale));
        const float gain=c.mute?0:std::pow(10.f,std::clamp(c.gainDb,-60,9)/20.f);
        const float dbLow=std::pow(10.f,(c.eqLow*w[Eq]+w[Bass]*9)/20);
        const float dbMid=std::pow(10.f,c.eqMid*w[Eq]/20);
        const float dbHigh=std::pow(10.f,c.eqHigh*w[Eq]/20);
        float swish=0;
        double closest=1;
        if(w[Whoosh]>0){
            for(double cut:c.cuts)closest=std::min(closest,std::abs(t-cut));
            closest=std::min(closest,std::abs(t-c.layers[Whoosh].start));
            swish=std::max(beat.drop,float(exp(-closest*7)));
        }
        for(int i=0;i<1600;++i){
            uint32_t n=uint32_t(frame)*1600+i;
            float a=Noise(n),b=Noise(n+139413);
            wind+=.026f*(a-wind);rain+=.19f*(b-rain);
            const float bed=w[Wind]*wind*(.43f+.16f*sinf(float(t)*1.3f))+w[RainSound]*(a-rain)*.088f+
                w[Whoosh]*swish*(rain*.44f+b*.085f);
            float background[2]{bed,bed};
            sounds.Mix(c,t+i/48000.,w,background[0],background[1]);
            const float peak=std::max(fabsf(in[i].l),fabsf(in[i].r));
            env+=(peak-env)*(peak>env?.015f:.00028f);
            const float target=std::clamp(.24f/std::max(.008f,env),.42f,3.8f);
            norm+=(target-norm)*(target<norm?.001f:.000025f);
            float level=gain*std::lerp(1.f,norm,w[Normalize]);
            if(env>.22f)level*=std::lerp(1.f,(.22f+(env-.22f)*.24f)/env,w[Compress]);
            for(int ch=0;ch<2;ch++){
                float x=(ch?in[i].r:in[i].l)*level;
                eqLow[ch]+= .016f*(x-eqLow[ch]);eqHigh[ch]+=.34f*(x-eqHigh[ch]);
                x=dbLow*eqLow[ch]+dbMid*(eqHigh[ch]-eqLow[ch])+dbHigh*(x-eqHigh[ch]);
                x+=background[ch];
                for(size_t k=0;k<3;++k)x+=extra[k].block[2*i+ch]/32768.f*w[Track1+k];
                float tail=reverb[(delay+48000-(ch?8087:5581))%48000]*.53f+
                           reverb[(delay+48000-(ch?11902:12778))%48000]*.29f;
                reverb[delay]=x+tail;
                delay=(delay+1)%48000;
                x=(x+tail*w[Hall]*.66f)*(1-mix);
                if(fabsf(x)>.91f)x=copysignf(.91f+.08f*tanhf((fabsf(x)-.91f)/.08f),x);
                out[i*2+ch]=short(std::lround(x*32767));
            }
        }
        return beat;
    }
};
}
