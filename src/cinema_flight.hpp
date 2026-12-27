#pragma once
#include "cinema.hpp"
namespace kg {
// Blender exports twenty poses with matching triangle order and baked feather shading.
class CorvusFlight {
    struct Sample { float x,y,z,tone; };
    std::vector<Sample> poses;
    unsigned count{};
    CorvusFlight(){
        std::ifstream file(fs::path(ExeDirectory())/L"assets"/L"Ravens.krfx",std::ios::binary);
        char magic[8]{};
        file.read(magic,8);file.read(reinterpret_cast<char*>(&count),4);
        if(!file||memcmp(magic,"KRFLY001",8)||!count||count%3||count>40000)
            throw std::runtime_error("Ravens.krfx: ungueltiges Flugmodell");
        poses.resize(20*count);
        if(!file.read(reinterpret_cast<char*>(poses.data()),std::streamsize(poses.size()*sizeof(Sample))))
            throw std::runtime_error("Ravens.krfx: fehlende Flugphasen");
    }
public:
    static const CorvusFlight& Model(){static const CorvusFlight flight;return flight;}
    template<class Vector>
    void Append(Vector& vertices,float t,float sx,float sy)const{
        for(int side:{-1,1}){
            const float phase=(t*7.2f+(side==1?.36f:0))*20;
            const auto* a=poses.data()+(int(phase)%20)*count;
            const auto* b=poses.data()+((int(phase)+1)%20)*count;
            float f=phase-floorf(phase);
            float x=7.6f*(t-.45f),y=-.12f+.17f*sinf(t*5)+side*.31f-.3f*t*t;
            float bank=side*.19f+.23f*sinf(9*t);
            float c=cosf(bank),s=sinf(bank);
            for(unsigned n=0;n<count;++n){
                float forward=std::lerp(a[n].x,b[n].x,f);
                float lateral=std::lerp(a[n].y,b[n].y,f);
                float up=std::lerp(a[n].z,b[n].z,f);
                float span=c*lateral-s*up,h=s*lateral+c*up;
                float px=side*(x+.52f*forward+.32f*span);
                float py=y-.56f*h-.045f*sinf(.314159f*phase);
                float distance=5.65f-2.6f*t-.32f*forward+.52f*span+side*.17f;
                float shade=std::lerp(a[n].tone,b[n].tone,f);
                bool eye=shade<0;
                vertices.push_back({px*sx,-py*sy,distance-.25f,distance,
                    eye?.1f:.018f+.34f*shade,eye?.62f:.011f+.23f*shade,eye?1.f:.008f+.14f*shade,-10.f});
            }
        }
    }
};
}
