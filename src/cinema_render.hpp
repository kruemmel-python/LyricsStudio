#pragma once
#include "cinema_audio.hpp"
#include "cinema_gpu.hpp"
#include "cinema_titles.hpp"

namespace kg {
struct CinemaFiles {
    fs::path script,pcm,log;
    CinemaFiles(){
        static std::atomic_uint id{};
        const auto base=fs::temp_directory_path()/(L"Klanggeist-"+std::to_wstring(GetCurrentProcessId())+
            L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(++id));
        script=base.wstring()+L".txt";
        pcm=base.wstring()+L".pcm";log=base.wstring()+L".log";
    }
    ~CinemaFiles(){
        std::error_code ec;
        for(auto& f:{script,pcm,log})fs::remove(f,ec);
    }
};
std::wstring CinemaInput(VideoExportJob job,const LyricsDocument* doc,CinemaFiles& files,int start,bool preview);

class CinemaVideo {
    CinemaFiles files;
    MoviePipe decoder;
    CinemaGpu gpu;
    CinemaTitles titles;
    std::stop_token token;
    int index;
    std::vector<BYTE> pixels;
    int width{},height{};
    bool Read(){
        BYTE header[54]{};
        if(decoder.Read(header,54,token)!=54)return false;
        int w{},h{};
        memcpy(&w,header+18,4);memcpy(&h,header+22,4);
        if(header[0]!='B'||header[1]!='M'||header[10]!=54||header[28]!=32||
           w<=0||h<=0||w>16384||h>16384||(width>0&&(width!=w||height!=h)))
            throw std::runtime_error("FFmpeg-Bildformat ungueltig.");
        if(!width){
            width=w;height=h;
            gpu.Init(w,h);
            pixels.resize(size_t(w)*h*4);
        }
        return decoder.Read(pixels.data(),DWORD(pixels.size()),token)==pixels.size();
    }
public:
    CinemaVideo(const VideoExportJob& job,const LyricsDocument* doc,int start,bool preview,std::stop_token stop)
        :titles(job,doc),token(stop),index(start-1){
        if(!decoder.Start(CinemaInput(job,doc,files,start,preview)))throw std::runtime_error("FFmpeg-Vorschau konnte nicht starten.");
    }
    int Width()const{return width;}
    int Height()const{return height;}
    void Frame(int n,const Cinema& c,double t,double duration,const MusicFrame& beat,std::vector<BYTE>& dst){
        while(index<n){
            if(!Read()){
                if(token.stop_requested())return;
                if(pixels.empty() || (index+2<n && t<duration-.12))
                    throw std::runtime_error("Videostrom endet vorzeitig. Eingabedatei und FFmpeg-Filter pruefen.");
                break;
            }
            ++index;
        }
        dst.resize(pixels.size());
        gpu.Render(c,t,duration,beat,pixels.data(),dst.data());
        const int bars=MatteHeight(c,width,height,t,duration,beat.power);
        titles.Apply(dst,width,height,n/30.,bars);
        ForegroundMatte(dst,width,height,bars);
    }
    void Fit(std::vector<BYTE>& dst)const{
        if(width==768 && height==432)return;
        if(width>768||height>432)throw std::runtime_error("Unerwartete Vorschaugroesse.");
        std::vector<BYTE> padded(768*432*4);
        for(int y=0;y<height;++y)
            memcpy(padded.data()+((y+(432-height)/2)*768+(768-width)/2)*4,dst.data()+y*width*4,width*4);
        padded.swap(dst);
    }
};
class CinemaEncoder {
    HANDLE process{},input{};
    void EndInput(){if(input){CloseHandle(input);input=nullptr;}}
public:
    ~CinemaEncoder(){
        EndInput();
        if(process){
            if(WaitForSingleObject(process,0)==WAIT_TIMEOUT){
                TerminateProcess(process,2);WaitForSingleObject(process,3000);
            }
            CloseHandle(process);
        }
    }
    void Start(const fs::path& exe,const VideoExportJob& job,const CinemaFiles& temp,bool audio,int w,int h,double duration){
        std::wstring cmd=L"\""+exe.wstring()+L"\" -hide_banner -loglevel error -nostdin -n -f rawvideo -pix_fmt bgra -s "+
            std::to_wstring(w)+L"x"+std::to_wstring(h)+L" -framerate 30 -i pipe:0";
        if(audio)cmd+=L" -f s16le -ar 48000 -ac 2"+MediaInput(temp.pcm)+L"-c:a aac -b:a 192k";
        cmd+=L" -c:v libx264 -preset veryfast -crf 18 -pix_fmt yuv420p -t "+Seconds(duration)+
            L" -movflags +faststart \""+job.outputPath.wstring()+L"\"";
        std::lock_guard lock(cinemaLaunchMutex);
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        HANDLE reader{};
        if(!CreatePipe(&reader,&input,&sa,4194304)) throw std::runtime_error("Encoder-Pipe fehlt.");
        SetHandleInformation(input,HANDLE_FLAG_INHERIT,0);
        auto log=CreateFileW(temp.log.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESTDHANDLES;
        si.hStdInput=reader;si.hStdOutput=si.hStdError=log;
        PROCESS_INFORMATION pi{};
        BOOL ok=CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
        CloseHandle(reader);if(log!=INVALID_HANDLE_VALUE)CloseHandle(log);
        if(!ok)throw std::runtime_error("FAST-Encoder konnte nicht starten.");
        CloseHandle(pi.hThread);process=pi.hProcess;
    }
    void Write(const std::vector<BYTE>& data,std::stop_token token){
        std::stop_callback cancel(token,[this]{TerminateProcess(process,2);});
        DWORD written{};
        if(!WriteFile(input,data.data(),DWORD(data.size()),&written,nullptr)||written!=data.size())
            throw std::runtime_error("FAST-Encoder hat das Schreiben abgebrochen.");
    }
    void Finish(std::stop_token token){
        EndInput();
        while(WaitForSingleObject(process,40)==WAIT_TIMEOUT)
            if(token.stop_requested())throw std::runtime_error("CANCELLED");
        DWORD code{};
        if(!GetExitCodeProcess(process,&code)||code!=0) throw std::runtime_error("MP4 konnte nicht abgeschlossen werden.");
    }
};
inline bool CinemaExport(const fs::path& exe,const VideoExportJob& job,const LyricsDocument& doc,
    std::atomic_bool& cancel,FfmpegVideoExporter::ProgressCallback progress,std::wstring& error){
    CinemaFiles temp;
    try{
        const bool song=job.movie.path.empty();
        const double duration=song?doc.Duration():job.movie.Duration();
        const int frames=int(std::ceil(duration*30-.000001));
        if(frames<=0)throw std::runtime_error("Ungueltige Dauer.");
        const bool audio=song||job.movie.audio||job.cinema.AddsAudio();
        auto clock=CinemaClock(job.cinema,frames);
        std::stop_source stop;
        std::jthread watch([&](std::stop_token end){
            while(!end.stop_requested()&&!cancel)Sleep(35);
            if(cancel)stop.request_stop();
        });
        auto token=stop.get_token();
        std::vector<MusicFrame> beats(frames);
        if(audio){
            std::ofstream pcm(temp.pcm,std::ios::binary);
            pcm.exceptions(std::ios::badbit|std::ios::failbit);
            CinemaAudio mixer(job,duration,0,token);
            SoundBlock block{};
            for(int i=0;i<frames&&!cancel;++i){
                beats[i]=mixer.Frame(i,clock,block);
                pcm.write(reinterpret_cast<char*>(block.data()),sizeof(block));
                if(i%90==0)progress(.1*i/frames,L"TATARUS · Tonspuren und Musikanalyse");
            }
            pcm.close();
        }
        if(cancel)return false;
        CinemaVideo video(job,song?&doc:nullptr,0,false,token);
        CinemaEncoder encoder;
        std::vector<BYTE> pixels;
        for(int i=0;i<frames;++i){
            video.Frame(int(clock[i]+.00001),job.cinema,i/30.,duration,beats[i],pixels);
            if(cancel)return false;
            if(!i)encoder.Start(exe,job,temp,audio,video.Width(),video.Height(),duration);
            encoder.Write(pixels,token);
            if(i%6==0)progress(.1+.89*i/frames,L"FAST Cinema · "+FormatTime(i/30.)+L" / "+FormatTime(duration));
        }
        encoder.Finish(token);
        return !cancel;
    }catch(const std::exception& e){
        error=cancel?L"CANCELLED":Utf8ToWide(e.what());
        if(!cancel && fs::is_regular_file(temp.log))error+=L" "+Utf8ToWide(ReadUtf8File(temp.log).substr(0,800));
        return false;
    }
}
}
