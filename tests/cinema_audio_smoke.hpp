#pragma once
#include "cinema_audio.hpp"
#include <iostream>
namespace kg {
inline bool VerifyMix(const fs::path& path){
    VideoExportJob job;
    job.audioPath=path;
    auto measure=[&](){
        const auto clock=CinemaClock(job.cinema,30);
        CinemaAudio mixer(job,1.,0,{});
        SoundBlock block{};
        double energy=0;
        for(int i=0;i<30;++i){
            mixer.Frame(i,clock,block);
            for(auto sample:block)energy+=double(sample)*sample;
        }
        return std::sqrt(energy/96000);
    };
    {
        Cinema c;
        float weights[FxCount]{};
        for(size_t id=CryingChild;id<Track1;++id){
            c.layers[id].enabled=true;
            c.layers[id].start=1.;
            weights[id]=.5f;
        }
        CinemaSounds sounds(c);
        auto sample=[&](double t){
            float left=0,right=0;
            sounds.Mix(c,t,weights,left,right);
            return left;
        };
        if(sample(.5)!=0 || sample(17)!=0)return false;
        const float together=sample(1.25);
        float sum=0;
        for(size_t id=CryingChild;id<Track1;++id){
            std::fill_n(weights,FxCount,0.f);
            weights[id]=.5f;
            sum+=sample(1.25);
        }
        if(std::abs(together-sum)>1e-6f)return false;
        c.layers[Laughter].loop=true;
        const float first=sample(1.25);
        if(first==0 || sample(1.25+7.6)!=first)return false;
    }
    double base=measure();
    job.cinema.gainDb=9;
    double gain=20*std::log10(measure()/base);
    std::cout<<"Gain "<<gain<<" dB"<<std::endl;
    if(fabs(gain-9)>.06)return false;
    job.cinema.mute=true;
    if(measure()!=0)return false;
    for(size_t n=Eq;n<FxCount;++n){
        job.cinema={};
        auto& fx=job.cinema.layers[n];fx.enabled=true;
        job.cinema.eqMid=6;
        if(n>=Wind)job.cinema.mute=true;
        if(n>=Track1){fx.file=path;fx.start=.1;fx.end=.9;}
        if(n==Compress)job.audioPath=path.parent_path()/"loud.wav";
        else job.audioPath=path;
        fx.enabled=false;
        double dry=measure();fx.enabled=true;
        const double wet=measure();
        std::cout<<n<<" dry "<<dry<<" wet "<<wet<<std::endl;
        if(!std::isfinite(wet)||wet<1||std::abs(wet-dry)<1)return false;
    }
    return true;
}
}
