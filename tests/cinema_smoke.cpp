#include "movie_preview.hpp"
#include "video_project.hpp"
#include "cinema_dialog_smoke.hpp"
#include <iostream>
#include "cinema_audio_smoke.hpp"
using namespace kg;
int wmain(int argc,wchar_t** argv){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    auto dir=fs::current_path();
    std::wstring error;
    LyricsDocument lyrics;
    if(!lyrics.Load(dir/"demo.lyrics.json",dir,error))return 1;
    if(argc>1 && std::wstring_view(argv[1])==L"mix")return VerifyMix(lyrics.AudioPath())?0:10;
    auto exe=FfmpegVideoExporter::FindExecutable(ExeDirectory());
    std::atomic_bool cancel{};
    if(argc>1&&std::wstring_view(argv[1])==L"project"){
        VideoProject p;
        auto& j=p.job;
        j.movie.path=dir/"raven-source.mp4";
        if(!ProbeMovie(j.movie)||!j.movie.Cut(80,90,false))return 20;
        p.position=17;p.in=30;p.out=100;p.directory=dir;
        auto& c=j.cinema;c.gainDb=9;c.cues[Drop]=true;
        auto& coin=c.layers[Raven];coin.enabled=true;coin.style=EmblemStyle::Ravens;
        coin.end=3.5;coin.keys={{0,.9f},{45,1.f}};
        auto n=c.AddEmblem(Raven,0,4,j.movie.Duration());
        c.Slot(Raven,n).style=EmblemStyle::Runes;
        auto file=dir/L"Überprüfung-226.kgvideo";
        p.Save(file);
        auto loaded=VideoProject::Load(file);
        auto& state=loaded.job.cinema;
        if(json::Dump(loaded.Encode())!=json::Dump(p.Encode())||state.EmblemAt(Raven,5)->style!=EmblemStyle::Runes||
           !state.Slot(Raven,1).keys.contains(165))return 21;
        loaded.job.outputPath=dir/("Repeat-"+std::to_string(GetCurrentProcessId())+".mp4");
        if(!FfmpegVideoExporter().Export(exe,loaded.job,lyrics,cancel,[](double,std::wstring){},error)){
            std::cerr<<WideToUtf8(error);return 22;
        }
        std::cout<<loaded.job.outputPath<<std::endl;
        j.movie={};j.audioPath=lyrics.AudioPath();j.lyricsJsonPath=lyrics.JsonPath();
        p.images={dir/"frame.png",dir/"raw.bmp"};j.visualTimeline=BuildEvenVisualTimeline(p.images,lyrics.Duration());
        j.preset.lyricsScale=1.35f;c.layers[Track1].file=j.audioPath;c.layers[Track1].enabled=true;
        p.Save(file);
        loaded=VideoProject::Load(file);
        if(json::Dump(loaded.Encode())!=json::Dump(p.Encode()))return 23;
        p.images.push_back(dir/"missing-image-226.png");p.Save(file);
        try{(void)VideoProject::Load(file);return 24;}catch(const std::runtime_error&){}
        fs::remove(file);return 0;
    }
    const bool kr=argc>1 && std::wstring_view(argv[1])==L"kr";
    if(kr||(argc>1 && std::wstring_view(argv[1])==L"raven")){
        VideoExportJob test;
        test.movie.path=dir/"raven-source.mp4";
        if(!ProbeMovie(test.movie))return 11;
        for(auto effect:{kr?KrEmblem:Raven,Scope,Fog,Ash})test.cinema.layers[effect].enabled=true;
        if(argc>2)test.cinema.layers[kr?KrEmblem:Raven].style=EmblemStyle(_wtoi(argv[2]));
        test.cinema.layers[Fog].strength=.28f;
        test.cinema.layers[Ash].strength=.36f;
        test.outputPath=dir/((kr?"KR-Emblem-":"Rabenbund-")+std::to_string(GetCurrentProcessId())+".mp4");
        if(!FfmpegVideoExporter().Export(exe,test,lyrics,cancel,[](double,std::wstring){},error)){
            std::cerr<<WideToUtf8(error);return 12;
        }
        std::cout<<test.outputPath<<std::endl;
        return 0;
    }
    if(argc>1 && std::wstring_view(argv[1])==L"ui"){
        VideoExportJob song;
        song.audioPath=lyrics.AudioPath();
        song.coverPath=dir/"frame.png";
        return DialogSmoke::Run(song,&lyrics)?0:7;
    }
    if(argc>1 && std::wstring_view(argv[1])==L"sfx"){
        for(auto effect:{Thunder,Crackle,CryingChild,WolfHowl,ClownTune,Laughter}){
            VideoExportJob test;
            test.movie.path=dir/"silent.mp4";
            if(!ProbeMovie(test.movie))return 11;
            test.cinema.layers[effect].enabled=true;
            test.outputPath=dir/(L"effect-"+std::to_wstring(effect)+L"-"+std::to_wstring(GetCurrentProcessId())+L".mp4");
            if(!FfmpegVideoExporter().Export(exe,test,lyrics,cancel,[](double,std::wstring){},error))return 12;
            std::cout<<test.outputPath<<std::endl;
            if(effect==Crackle){
                CinemaAudio audio(test,23.,0,{});
                const auto clock=CinemaClock(test.cinema,690);
                SoundBlock block{};
                std::ofstream seam("sound221/seam.raw",std::ios::binary);
                for(int n=0;n<690;n++){
                    audio.Frame(n,clock,block);
                    if(n>=570)seam.write(reinterpret_cast<const char*>(block.data()),sizeof(block));
                }
            }
        }
        return 0;
    }
    MoviePreview preview;
    bool hd=argc>1&&std::wstring_view(argv[1])==L"hd";
    for(int test=hd?3:0;test<4;++test){
        bool song=test>=2;
        VideoExportJob job;
        job.outputPath=dir/("test-cinema-"+std::to_string(test)+"-"+std::to_string(GetCurrentProcessId())+".mp4");
        if(!hd)job.preset.size={640,360};
        job.audioPath=lyrics.AudioPath();
        auto& c=job.cinema;
        if(song){
            std::vector<fs::path> paths{dir/"frame.png"};
            if(test==3)paths.push_back(dir/"raw.bmp");
            job.visualTimeline=BuildEvenVisualTimeline(paths,lyrics.Duration());
            c.sections={{0,1.5,2},{1.5,3,3}};
            c.cuts={1.5};
        }else{
            job.movie.path=dir/(test?"silent.mp4":"timing.mp4");
            if(!ProbeMovie(job.movie)||!job.movie.Cut(30,120,true))return 2;
        }
        if((test==1||test==2)&&!DialogSmoke::Run(job,song?&lyrics:nullptr))return 7;
        c.Preset(test);
        if(test==0||test==3){
            for(auto& l:c.layers)l.enabled=true;
            c.cues.fill(true);
            for(size_t i=Track1;i<FxCount;++i){
                auto& track=c.layers[i];
                track.file=lyrics.AudioPath();track.strength=.06f;track.start=.1*(i-Track1);
                track.loop=true;
            }
            c.eqLow=2;c.eqHigh=-3;
            c.layers[Fire].keys={{0,.2f},{65,.9f}};
        }
        c.layers[Scope].enabled=true;
        c.layers[Scope].strength=1;
        job.preset.lyricsPosition=.86f;
        c.layers[Fog].enabled=c.layers[Glitter].enabled=true;
        for(int frame:{0,51,89,80}){
            preview.Start(job,song?&lyrics:nullptr,frame,frame==80);
            bool done=false;int last=-1;
            auto deadline=GetTickCount64()+30000;
            while(!done&&GetTickCount64()<deadline){
                std::vector<BYTE> pixels;int n{};
                if(preview.Poll(pixels,n,done,error)){
                    if(!error.empty()){std::cerr<<test<<" preview "<<frame<<" "<<WideToUtf8(error)<<"\n";return 3;}
                    if(pixels.size()==768*432*4){
                        last=n;
                        int w=song?768:(test?324:576);
                        int rows=MatteHeight(c,w,432,n/30.,3,0);
                        for(int y=0;y<rows;++y)for(int x=0;x<768;++x)
                            for(int ch=0;ch<3;++ch)if(pixels[(y*768+x)*4+ch] || pixels[((431-y)*768+x)*4+ch])return 8;
                    }
                }
                Sleep(5);
            }
            if(last!=(frame==80?89:frame))return 4;
        }
        FfmpegVideoExporter exp;
        if(!exp.Export(exe,job,lyrics,cancel,[](double,std::wstring){},error)){
            std::cerr<<test<<" export "<<WideToUtf8(error)<<"\n";return 5;
        }
        MovieEdit result;result.path=job.outputPath;
        if(!ProbeMovie(result)||result.Frames()!=90||result.audio!=(test!=1))return 6;
        std::cout<<"OK "<<result.path<<std::endl;
    }
}
