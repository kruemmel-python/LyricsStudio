#pragma once
#include "common.hpp"
#include "cinema.hpp"
#include <cmath>

namespace kg {

// Half-open source intervals on a 30 fps editing grid. Each frame spans
// exactly 1600 audio samples at 48 kHz, even after repeated cuts.
struct MovieEdit {
    struct Span { int first, end; };
    fs::path path;
    Cinema cinema;
    std::vector<Span> spans;
    bool audio{};
    static constexpr int maxGainDb=9;
    int gainDb{};
    bool mono{}, vivid{}, vignette{}, fade{}, mirror{}, mute{};

    bool fire{},fog{},glitter{};
    // Work on small alpha masks. Each layer has its own time and labels,
    // so enabling one effect never replaces another.
    std::wstring Layers(int start) const {
        std::wstring graph;
        const auto time=L"st(0,T+"+std::to_wstring(start/30.0)+L");";
        auto layer=[&](std::wstring id,std::wstring size,std::wstring color,std::wstring alpha){
            graph+=L",split=3[b"+id+L"][r"+id+L"][m"+id+L"];[m"+id+L"]scale="+size+
                L",format=yuva444p,geq="+color+L":a='"+time+alpha+L"'[a"+id+
                L"];[a"+id+L"][r"+id+L"]scale=rw:rh[s"+id+L"];[b"+id+L"][s"+id+L"]overlay=shortest=1";
        };
        if(fire) layer(L"fire",L"160:90",L"lum='90+115*pow(Y/H,12)':cb=46:cr='232-72*pow(Y/H,12)'",
            L"st(1,X+2*sin(Y*.23+ld(0)*6+X*.14)+sin(Y*.64+ld(0)*11));"
            L"st(2,9+4*sin(ld(1)*.39+ld(0)*3)+3*sin(ld(1)*.87-ld(0)*4)+2*sin(ld(1)*1.6+ld(0)*8));"
            L"clip(110+30*(ld(2)+Y-H),0,240)");
        if(fog) layer(L"fog",L"128:72",L"lum=218:cb=138:cr=122",
            L"st(1,X-ld(0)*4+4*sin(Y*.27+ld(0)));"
            L"st(2,Y+4*sin(X*.08+ld(0)*.7)+2*sin(ld(1)*.15));"
            L"clip((Y/H)*(.5+Y/H)*(40+18*sin(ld(2)*.32)+14*sin(ld(1)*.11+ld(2)*.19)+8*sin(ld(2)*.7+ld(1)*.24)),0,112)");
        if(glitter) layer(L"stars",L"320:180",L"lum=232:cb=72:cr=148",
            L"st(1,floor(X/32)*71+floor(Y/30)*137);"
            L"st(2,abs(mod(X,32)-16-10*sin(ld(1)*.7)));"
            L"st(3,abs(mod(Y,30)-15-9*cos(ld(1)*.9)));"
            L"st(4,max(0,sin(ld(0)*(2+sin(ld(1)))+ld(1))));"
            L"255*pow(ld(4),6)*exp(-.38*(ld(2)+ld(3))-.88*ld(2)*ld(3))");
        return graph;
    }

    int Frames() const {
        int n=0;
        for(auto s:spans) n+=s.end-s.first;
        return n;
    }
    double Duration() const { return Frames()/30.0; }
    int Frame(double t) const { return std::clamp(static_cast<int>(std::lround(t*30)),0,Frames()); }

    std::vector<Span> Slice(int a,int b) const {
        std::vector<Span> out;
        for(auto s:spans){
            const int length=s.end-s.first;
            if(a<length && b>0) out.push_back({s.first+std::max(0,a),s.first+std::min(length,b)});
            a-=length;
            b-=length;
        }
        return out;
    }
    bool Cut(int a,int b,bool keep){
        if(a<0 || b>Frames() || a>=b || b-a==Frames()) return false;
        auto next=Slice(a,b);
        if(!keep){
            next=Slice(0,a);
            auto tail=Slice(b,Frames());
            next.insert(next.end(),tail.begin(),tail.end());
        }
        if(next.size()>100) return false;
        spans=std::move(next);
        return true;
    }

    // Seek once, then discard gaps in a single decoding pass.
    std::wstring Filter(bool sound,int start,bool preview) const {
        const auto parts=Slice(start,Frames());
        const int base=SeekFrame(start);
        std::wstring select;
        for(auto s:parts){
            if(!select.empty()) select+=L"+";
            select+=L"between(n,"+std::to_wstring(s.first-base)+L","+std::to_wstring(s.end-base-1)+L")";
        }
        std::wstring f=sound?
            L"aresample=48000:async=1:first_pts=0,apad,atrim=end_sample="+std::to_wstring((parts.back().end-base)*1600LL)+
            L",asetnsamples=n=1600:p=1,aselect='"+select+L"',asetpts=N/SR/TB":
            L"fps=30:start_time=0:round=up,select='"+select+L"',setpts=N/(30*TB)";
        if(sound){
            f+=mute?L",volume=0":L",volume="+std::to_wstring(std::min(maxGainDb,gainDb))+L"dB";
            if(gainDb>0 && !mute) f+=L",alimiter=limit=0.98:level=false:latency=true";
        }else{
            if(preview) f+=L",scale=768:432:force_original_aspect_ratio=decrease:force_divisible_by=2:reset_sar=1";
            else f+=L",pad=ceil(iw/2)*2:ceil(ih/2)*2";
            if(mirror) f+=L",hflip";
            if(vivid) f+=L",eq=contrast=1.12:saturation=1.35";
            if(mono) f+=L",hue=s=0";
            if(vignette) f+=L",vignette";
            f+=Layers(start);
        }
        if(fade){
            const double d=std::min(1.0,Duration()/2);
            const std::wstring name=sound?L",afade":L",fade";
            f+=sound?L",asetpts=PTS+":L",setpts=PTS+";
            f+=std::to_wstring(start)+L"/(30*TB)"+name+L"=in:d="+std::to_wstring(d)+name+
               L"=out:st="+std::to_wstring(Duration()-d)+L":d="+std::to_wstring(d);
            f+=sound?L",asetpts=PTS-STARTPTS":L",setpts=PTS-STARTPTS";
        }
        if(preview && !sound) f+=L",pad=768:432:(ow-iw)/2:(oh-ih)/2,setsar=1";
        return f;
    }
    // Decode from a whole second before the requested frame. Otherwise
    // seeking past the final source timestamp can return an empty picture
    // when the source frame rate is lower than the editing rate.
    int SeekFrame(int start) const {
        return std::max(0,Slice(start,Frames()).front().first/30-1)*30;
    }
    std::wstring InputLength(int start) const {
        return std::to_wstring((spans.back().end-SeekFrame(start))/30.0);
    }
    std::wstring Seek(int start) const {
        return std::to_wstring(SeekFrame(start)/30.0);
    }
};
}
