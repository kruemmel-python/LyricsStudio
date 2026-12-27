#include "cinema_gpu.hpp"
#include <iostream>
using namespace kg;
int main(int argc,char** argv){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    try{
        CinemaGpu gpu;
        gpu.Init(640,360);
        std::vector<BYTE> pixels(640*360*4),out(pixels.size());
        for(size_t n=0;n<pixels.size();n+=4){
            pixels[n]=BYTE(n/4%640/4);pixels[n+1]=BYTE(n/4/640/3);pixels[n+2]=BYTE(58+((n/32)%2)*38);pixels[n+3]=255;
        }
        Cinema c;
        if(argc>1){
            const bool quick=std::string_view(argv[1])=="quick";
            for(int y=0;y<360;++y)for(int x=0;x<640;++x){
                int j=4*(640*y+x);
                float r=hypotf(float(x-320),float(y-180))*.004f;
                pixels[j]=BYTE(19+62*expf(-r*r));pixels[j+1]=BYTE(10+40*expf(-r*r));pixels[j+2]=BYTE(7+19*expf(-r*r));
            }
            for(int mode=1;mode<=6;++mode){
                std::ofstream file("pair"+std::to_string(mode)+(quick?"-test.bgra":".bgra"),std::ios::binary);
                std::vector<BYTE> pair(out.size()*2);
                for(int n=0;n<240;++n){
                    if(quick && n!=18 && n!=43 && n!=64 && n!=110 && n!=190)continue;
                    for(auto id:{Raven,KrEmblem}){
                        c={};auto& coin=c.layers[id];coin.enabled=true;coin.style=EmblemStyle(mode);
                        c.layers[Fog].enabled=true;c.layers[Fog].strength=.17f;
                        gpu.Render(c,n/30.,8,{},pixels.data(),out.data());
                        for(int y=0;y<360;++y)memcpy(pair.data()+(1280*y+(id==Raven?0:640))*4,out.data()+2560*y,2560);
                    }
                    file.write(reinterpret_cast<const char*>(pair.data()),pair.size());
                }
                std::cout<<"mode "<<mode<<std::endl;
            }
            return 0;
        }
        gpu.Render(c,1,6,{},pixels.data(),out.data());
        if(out!=pixels) return 2;
        for(size_t i=0;i<10;i++){
            c.Preset(int(i));
            gpu.Render(c,1.3,6,{},pixels.data(),out.data());
            ForegroundMatte(out,640,360,MatteHeight(c,640,360,1.3,6,0));
            if(out==pixels)return 3;
            std::ofstream file("look"+std::to_string(i)+".rgba",std::ios::binary);
            file.write(reinterpret_cast<const char*>(out.data()),out.size());
        }
        for(size_t n=0;n<Eq;++n) {
            if(n==Stabilize || n==Ramp)continue;
            c={}; c.layers[n].enabled=true;
            bool different=false;
            for(double t:{0.,.11,1.26,3.54}){
                gpu.Render(c,t,6,{},pixels.data(),out.data());
                ForegroundMatte(out,640,360,MatteHeight(c,640,360,t,6,0));
                different|=out!=pixels;
            }
            if(!different){std::cerr<<"inactive "<<n;return 4;}
        }
        for(auto id:{Raven,KrEmblem}){
            c={};c.layers[id].enabled=true;
            gpu.Render(c,3.,9,{},pixels.data(),out.data());
            auto still=out;
            gpu.Render(c,5.966,9,{},pixels.data(),out.data());
            if(still!=out||out==pixels)return 9;
            gpu.Render(c,6.,9,{},pixels.data(),out.data());
            if(still==out)return 13;
            gpu.Render(c,6.35,9,{},pixels.data(),out.data());
            if(still==out||out==pixels)return 10;
            auto exploded=out;
            gpu.Render(c,8.,9,{},pixels.data(),out.data());
            if(out!=pixels)return 11;
            gpu.Render(c,6.35,9,{},pixels.data(),out.data());
            if(out!=exploded)return 12;
        }
        c={};c.layers[Ramp].enabled=true;c.layers[Ramp].strength=1;
        auto map=CinemaClock(c,180);
        if(map[90]>=75||map[180]!=180||!std::is_sorted(map.begin(),map.end()))return 5;
        auto& fog=c.layers[Fog];fog.enabled=true;fog.start=1;fog.end=5;fog.fadeIn=.5;fog.fadeOut=1;
        fog.keys={{30,.2f},{120,.8f}};
        if(fog.Weight(1,6)!=0||std::abs(fog.Weight(2.5,6)-.5f)>.001f||fog.Weight(5,6)!=0)return 6;
        c={};c.layers[Stabilize].enabled=true;
        gpu.Render(c,1,6,{},pixels.data(),out.data());
        if(out==pixels)return 7;
        for(size_t i=0;i<CueCount;i++){
            c={};c.cues[i]=true;
            if(i==Outro)c.layers[Ash].enabled=true;
            auto base=out;
            gpu.Render(c,1.1,6,{},pixels.data(),base.data());
            gpu.Render(c,1.1,6,{1,1,1,1,1,1,1,1,1},pixels.data(),out.data());
            if(base==out){std::cerr<<"inactive cue "<<i;return 8;}
        }
        CinemaGpu warp;
        warp.Init(128,72,true);
        c.Preset(4);warp.Render(c,1,6,{},pixels.data(),out.data());
        std::cout<<"GPU + WARP OK";
    }catch(const std::exception& e){std::cerr<<e.what();return 1;}
}
