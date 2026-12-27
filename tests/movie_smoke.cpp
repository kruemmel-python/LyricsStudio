#include "movie_preview.hpp"
#include "video_export_controller.hpp"
#include <iostream>

using namespace kg;

// Supply a six-second video and an unused output path. Test both a silent
// portrait source and a landscape source with sound.
int wmain(int argc,wchar_t** argv){
    if(argc!=3) return 1;
    VideoExportJob job;
    auto& m=job.movie;
    m.path=fs::absolute(argv[1]);
    job.outputPath=fs::absolute(argv[2]);
    if(!ProbeMovie(m) || m.Frames()!=180) return 2;
    const auto full=m;
    if(!m.Cut(15,165,true) || !m.Cut(30,60,false) || !m.Cut(60,90,false)
       || m.Frames()!=90 || m.spans.size()!=3 || m.spans.back().first!=135 || m.Cut(0,90,false)) return 3;
    m.gainDb=MovieEdit::maxGainDb;
    if(m.gainDb!=9 || m.Filter(true,0,false).find(L"volume=9dB")==std::wstring::npos) return 9;
    m.fire=m.fog=m.glitter=true;
    m.fade=m.vignette=m.mirror=m.vivid=true;
    MoviePreview preview;
    std::wstring error;
    std::vector<std::vector<BYTE>> results;
    for(int mode=0;mode<6;++mode){
        const bool play=mode==5;
        auto settings=mode==0?full:m;
        if(mode==1 || mode==2) settings.fire=false;
        if(mode==1 || mode==3) settings.glitter=false;
        const int position=mode==0?179:play?0:45;
        preview.Start(settings,position,play);
        bool done=false;
        int last=-1;
        auto deadline=GetTickCount64()+15000;
        while(!done && GetTickCount64()<deadline){
            std::vector<BYTE> pixels;
            int frame{};
            if(preview.Poll(pixels,frame,done,error)){
                if(!error.empty()){std::wcerr<<error; return 4;}
                if(!pixels.empty()){
                    last=frame;
                    if(!play && mode>0){
                        for(const auto& earlier:results) if(earlier==pixels) return 8;
                        results.push_back(std::move(pixels));
                    }
                }
            }
            Sleep(5);
        }
        if(!done || last!=(play?89:position)) {std::cerr<<"done "<<done<<" last "<<last<<" play "<<play<<"\n";return 5;}
    }
    MSG msg{};
    PeekMessageW(&msg,nullptr,0,0,PM_NOREMOVE);
    HWND window=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    VideoExportController controller(window);
    if(!window || !controller.Start(job,error)) return 6;
    bool ok=false;
    do{
        while(PeekMessageW(&msg,window,WM_KG_EXPORT_EVENT,WM_KG_EXPORT_EVENT,PM_REMOVE)){
            std::unique_ptr<ExportProgress> e(reinterpret_cast<ExportProgress*>(msg.lParam));
            std::wcout<<e->message<<L"\n";
            if(e->state==ExportState::Done) ok=true;
        }
        Sleep(5);
    }while(controller.Running() || PeekMessageW(&msg,window,WM_KG_EXPORT_EVENT,WM_KG_EXPORT_EVENT,PM_NOREMOVE));
    DestroyWindow(window);
    MovieEdit result;
    result.path=job.outputPath;
    return ok && ProbeMovie(result) && result.Frames()==90 && result.audio==m.audio ? 0 : 7;
}
