#pragma once
#include "movie_preview.hpp"
#include "mini_json.hpp"

namespace kg {
// Version 1 stores the 2.2.6 effect order. Each array entry is one placement.
struct VideoProject {
    VideoExportJob job;
    MovieEdit original;
    int position{},in{},out{};
    fs::path directory,album;
    std::vector<fs::path> images;
    bool useAll{true};

    using J=json::Value;
    using A=J::Array;
    using O=J::Object;
    static void Require(bool ok){
        if(!ok)throw std::runtime_error("Ungültige oder unvollständige Videoprojektdatei.");
    }
    static const J& Get(const J& v,const char* key){
        auto p=v.Find(key);Require(p!=nullptr);return *p;
    }
    static double Num(const J& v,double lo=0,double hi=10000000){
        double x=v.AsNumber();Require(v.IsNumber()&&std::isfinite(x)&&x>=lo&&x<=hi);return x;
    }
    static int Int(const J& v,int lo=0,int hi=300000000){
        double n=Num(v,lo,hi);Require(n==std::floor(n));return int(n);
    }
    static bool Flag(const J& v){Require(v.IsBool());return v.AsBool();}
    static const A& List(const J& v){Require(v.IsArray());return v.AsArray();}
    static const A& Row(const J& v,size_t n){auto& a=List(v);Require(a.size()==n);return a;}
    static std::string Path(const fs::path& p){return WideToUtf8(p.wstring());}
    static fs::path ReadPath(const J& v,bool required=true){
        Require(v.IsString()&&v.AsString().find(char(0))==std::string::npos);
        fs::path p=Utf8ToWide(v.AsString());
        Require((p.empty()&&!required)||(!p.empty()&&p.is_absolute()&&p.wstring().find_first_of(L"\"\r\n")==std::wstring::npos));
        if(required&&!fs::is_regular_file(p))throw std::runtime_error("Quelldatei fehlt oder wurde verschoben.\n"+Path(p));
        return p;
    }
    static J Pack(const Layer& e){
        A keys;
        for(auto [at,value]:e.keys)keys.emplace_back(A{double(at),value});
        return O{{"active",e.enabled},{"reactive",e.reactive},{"style",double(e.style)},
                 {"strength",e.strength},{"opacity",e.opacity},{"speed",e.speed},{"scale",e.scale},
                 {"color",double(e.color)},{"time",A{e.start,e.end,e.fadeIn,e.fadeOut}},
                 {"keys",std::move(keys)},{"file",Path(e.file)},{"loop",e.loop}};
    }
    static Layer Unpack(const J& v,bool track){
        Layer e;
        e.enabled=Flag(Get(v,"active"));e.reactive=Flag(Get(v,"reactive"));
        e.style=EmblemStyle(Int(Get(v,"style"),0,int(std::size(emblemNames))-1));
        e.strength=float(Num(Get(v,"strength"),0,1));e.opacity=float(Num(Get(v,"opacity"),0,1));
        e.speed=float(Num(Get(v,"speed"),.25,3));e.scale=float(Num(Get(v,"scale"),.25,3));
        e.color=COLORREF(Int(Get(v,"color"),0,0xffffff));
        auto& times=Row(Get(v,"time"),4);
        e.start=Num(times[0]);e.end=Num(times[1]);e.fadeIn=Num(times[2]);e.fadeOut=Num(times[3]);
        for(auto& k:List(Get(v,"keys"))){
            auto& key=Row(k,2);e.keys[Int(key[0],-300000000)]=float(Num(key[1],0,1));
        }
        e.file=ReadPath(Get(v,"file"),track&&e.enabled);
        e.loop=Flag(Get(v,"loop"));
        return e;
    }
    J Encode()const{
        const auto& c=job.cinema;
        A fx,cues,spans,paths,clips;
        for(size_t id=0;id<FxCount;++id){
            A slots;
            for(size_t i=0;i<c.Slots(id);++i)slots.push_back(Pack(c.Slot(id,i)));
            fx.emplace_back(std::move(slots));
        }
        for(bool cue:c.cues)cues.emplace_back(cue);
        for(auto span:job.movie.spans)spans.emplace_back(A{double(span.first),double(span.end)});
        for(auto& p:images)paths.emplace_back(Path(p));
        for(auto& clip:job.visualTimeline.clips)clips.emplace_back(A{
            Path(clip.imagePath),clip.start,clip.end,double(clip.transition),clip.transitionSeconds,
            clip.style.zoomGain,clip.style.driftGain,clip.style.lyricsScale});
        const auto& p=job.preset;
        return O{{"format","Klanggeist.Video/1"},{"movie",Path(job.movie.path)},{"audio",Path(job.audioPath)},
            {"lyrics",Path(job.lyricsJsonPath)},{"cover",Path(job.coverPath)},{"album",Path(album)},
            {"images",std::move(paths)},{"clips",std::move(clips)},{"useAll",useAll},
            {"directory",Path(directory)},{"position",double(position)},{"marks",A{double(in),double(out)}},
            {"spans",std::move(spans)},{"effects",std::move(fx)},{"cues",std::move(cues)},
            {"mix",A{double(c.gainDb),c.mute,c.eqLow,c.eqMid,c.eqHigh,c.focusX,c.focusY}},
            {"text",A{p.lyricsScale,p.lyricsPosition,p.lyricsColor.red,p.lyricsColor.green,p.lyricsColor.blue}}};
    }
    void Save(const fs::path& target)const{
        auto data=json::Dump(Encode());
        if(data.size()>32*1024*1024)throw std::runtime_error("Projektdatei ist zu groß.");
        auto tmp=target;
        tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        try{
            std::ofstream file;
            file.exceptions(std::ios::failbit|std::ios::badbit);
            file.open(tmp,std::ios::binary|std::ios::trunc);
            file.write(data.data(),std::streamsize(data.size()));file.close();
            if(!MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
                throw std::runtime_error("Projekt kann nicht ersetzt werden. Schreibrechte prüfen.");
        }catch(...){std::error_code ec;fs::remove(tmp,ec);throw;}
    }
    static VideoProject Load(const fs::path& file){
        Require(fs::file_size(file)<=32*1024*1024);
        const auto root=json::Parse(ReadUtf8File(file));
        auto field=[&](const char* name)->const J&{return Get(root,name);};
        Require(field("format").AsString()=="Klanggeist.Video/1");
        VideoProject result;
        auto& j=result.job;
        auto& c=j.cinema;
        result.directory=ReadPath(field("directory"),false);
        result.position=Int(field("position"));
        auto& marks=Row(field("marks"),2);result.in=Int(marks[0]);result.out=Int(marks[1]);
        auto& mix=Row(field("mix"),7);
        c.gainDb=Int(mix[0],-60,9);c.mute=Flag(mix[1]);
        c.eqLow=float(Num(mix[2],-12,12));c.eqMid=float(Num(mix[3],-12,12));c.eqHigh=float(Num(mix[4],-12,12));
        c.focusX=float(Num(mix[5],0,1));c.focusY=float(Num(mix[6],0,1));
        auto& text=Row(field("text"),5);
        j.preset.lyricsScale=float(Num(text[0],.1,5));j.preset.lyricsPosition=float(Num(text[1],0,1));
        j.preset.lyricsColor={float(Num(text[2],0,1)),float(Num(text[3],0,1)),float(Num(text[4],0,1))};
        auto& cues=Row(field("cues"),CueCount);
        for(size_t i=0;i<CueCount;++i)c.cues[i]=Flag(cues[i]);
        auto& fx=Row(field("effects"),FxCount);
        for(size_t id=0;id<FxCount;++id){
            auto& slots=List(fx[id]);Require(!slots.empty()&&(slots.size()==1||Cinema::IsEmblem(id)));
            c.layers[id]=Unpack(slots.front(),id>=Track1);
            for(size_t n=1;n<slots.size();++n)c.extraEmblems[id-Raven].push_back(Unpack(slots[n],false));
        }
        if(!field("movie").AsString().empty()){
            result.original.path=ReadPath(field("movie"));
            if(!ProbeMovie(result.original))throw std::runtime_error("Video kann nicht gelesen werden.");
            auto& m=j.movie;m.path=result.original.path;m.audio=result.original.audio;
            const auto& spans=List(field("spans"));Require(!spans.empty()&&spans.size()<=100);
            int prev=0;
            for(auto& s:spans){
                auto& row=Row(s,2);
                int first=Int(row[0],prev),end=Int(row[1],first+1,result.original.Frames());
                m.spans.push_back({first,end});prev=end;
            }
            Require(result.in<=m.Frames()&&result.out<=m.Frames()&&result.position<=m.Frames());
            m.cinema=c;
        }else{
            j.audioPath=ReadPath(field("audio"));j.lyricsJsonPath=ReadPath(field("lyrics"));
            j.coverPath=ReadPath(field("cover"),!field("cover").AsString().empty());
            result.album=ReadPath(field("album"),!field("album").AsString().empty());
            result.useAll=Flag(field("useAll"));
            for(auto& v:List(field("images")))result.images.push_back(ReadPath(v));
            for(auto& v:List(field("clips"))){
                auto& a=Row(v,8);
                VisualClip clip;
                clip.imagePath=ReadPath(a[0]);clip.start=Num(a[1]);clip.end=Num(a[2]);
                Require(clip.end>clip.start);
                clip.transition=VisualTransition(Int(a[3],0,1));clip.transitionSeconds=Num(a[4]);
                clip.style={float(Num(a[5],0,10)),float(Num(a[6],0,10)),float(Num(a[7],0,10))};
                j.visualTimeline.clips.push_back(clip);
            }
        }
        return result;
    }
};
}
