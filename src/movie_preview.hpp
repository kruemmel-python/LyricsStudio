#pragma once
#include "cinema_render.hpp"
#include "ffmpeg_video_exporter.hpp"
#include <xaudio2.h>
#include <thread>
#include <mutex>
#include <array>

namespace kg {

inline bool ProbeMovie(MovieEdit& m){
    MoviePipe info;
    if(!info.Start(L"-i \""+m.path.wstring()+L"\"",true)) return false;
    std::string log(262144,' ');
    log.resize(info.Read(log.data(),static_cast<DWORD>(log.size()),{},GetTickCount64()+5000));
    const auto at=log.find("Duration: ");
    int h{},min{};
    double sec{};
    if(at==std::string::npos || sscanf_s(log.c_str()+at,"Duration: %d:%d:%lf",&h,&min,&sec)!=3) return false;
    const double duration=h*3600.0+min*60.0+sec;
    if(!(duration>0 && duration<1e7)) return false;
    bool video=false;
    std::istringstream lines(log);
    for(std::string line;std::getline(lines,line);){
        if(line.find("Stream #")==std::string::npos) continue;
        if(line.find("Video:")!=std::string::npos && line.find("attached pic")==std::string::npos) video=true;
        if(line.find("Audio:")!=std::string::npos) m.audio=true;
    }
    m.spans={{0,std::max(1,static_cast<int>(std::lround(duration*30)))}};
    return video;
}

class MoviePreview {
    std::mutex lock_;
    std::vector<BYTE> pending_;
    int frame_{};
    bool done_{};
    std::wstring error_;
    std::jthread worker_;

    struct Playback {
        ComPtr<IXAudio2> engine;
        IXAudio2MasteringVoice* master{};
        IXAudio2SourceVoice* voice{};
        std::array<SoundBlock,6> blocks{};
        ~Playback(){if(voice)voice->DestroyVoice();if(master)master->DestroyVoice();}
        void Open(){
            WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
            if(FAILED(XAudio2Create(engine.GetAddressOf()))||FAILED(engine->CreateMasteringVoice(&master))||
                FAILED(engine->CreateSourceVoice(&voice,&fmt)))throw std::runtime_error("Tonausgabe nicht verfuegbar.");
        }
    };
    void Decode(std::stop_token stop,const VideoExportJob& job,const LyricsDocument* doc,int start,bool play){
        const auto& m=job.movie;
        const double duration=doc?doc->Duration():m.Duration();
        const int count=int(std::ceil(duration*30-.000001));
        if(count<=0)return;
        start=std::clamp(start,0,count-1);
        auto clock=CinemaClock(job.cinema,count);
        const int first=int(clock[start]+.00001);
        CinemaVideo video(job,doc,first,true,stop);
        const bool audio=doc||m.audio||job.cinema.AddsAudio();
        Playback output;
        const bool audible=audio && play && ((!job.cinema.mute&&!m.mute)||job.cinema.AddsAudio());
        std::unique_ptr<CinemaAudio> mixer;
        if(audio && (play || job.cinema.Active())){
            mixer=std::make_unique<CinemaAudio>(job,duration,first,stop);
            if(audible)output.Open();
        }
        std::array<MusicFrame,6> music{};
        std::vector<BYTE> pixels;
        int submitted=start;
        using Clock=std::chrono::steady_clock;
        auto began=Clock::now();
        for(int i=start;i<count && !stop.stop_requested();++i){
            while(mixer && submitted<std::min(i+(audible?4:1),count)&&!stop.stop_requested()){
                SoundBlock& block=output.blocks[submitted%6];
                music[submitted%6]=mixer->Frame(submitted,clock,block);
                if(audible){
                    XAUDIO2_BUFFER buf{};
                    buf.AudioBytes=sizeof(block);
                    buf.pAudioData=reinterpret_cast<BYTE*>(block.data());
                    if(FAILED(output.voice->SubmitSourceBuffer(&buf)))throw std::runtime_error("Tonpuffer nicht verfuegbar.");
                }
                ++submitted;
            }
            video.Frame(int(clock[i]+.00001),job.cinema,i/30.,duration,music[i%6],pixels);
            if(stop.stop_requested())break;
            video.Fit(pixels);
            if(i==start){
                began=Clock::now();
                if(audible && FAILED(output.voice->Start()))throw std::runtime_error("Ton konnte nicht starten.");
            }
            while(!stop.stop_requested()){
                if(audible){
                    XAUDIO2_VOICE_STATE state{};
                    output.voice->GetState(&state);
                    if(state.SamplesPlayed>=1600ULL*(i-start)||!state.BuffersQueued)break;
                }else if(std::chrono::duration<double>(Clock::now()-began).count()>=(i-start)/30.)break;
                Sleep(2);
            }
            {
                std::lock_guard guard(lock_);
                pending_.swap(pixels);
                frame_=i;
            }
            if(!play)break;
        }
        if(audible&&!stop.stop_requested())Sleep(34);
    }
public:
    void Stop(){
        worker_.request_stop();
        if(worker_.joinable())worker_.join();
        pending_.clear();done_=false;error_.clear();
    }
    void Start(const MovieEdit& m,int frame,bool play){
        VideoExportJob job;job.movie=m;Start(job,nullptr,frame,play);
    }
    void Start(VideoExportJob job,const LyricsDocument* lyrics,int frame,bool play){
        Stop();
        auto doc=lyrics?std::make_shared<LyricsDocument>(*lyrics):nullptr;
        worker_=std::jthread([this,job=std::move(job),doc,frame,play](std::stop_token token){
            HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            try{Decode(token,job,doc.get(),frame,play);}
            catch(const std::exception& e){std::lock_guard guard(lock_);error_=Utf8ToWide(e.what());}
            if(SUCCEEDED(hr))CoUninitialize();
            std::lock_guard guard(lock_);
            done_=true;
        });
    }

    bool Poll(std::vector<BYTE>& pixels,int& frame,bool& done,std::wstring& error){
        std::lock_guard guard(lock_);
        if(pending_.empty() && !done_) return false;
        pixels.swap(pending_);
        frame=frame_;done=done_;done_=false;
        error.swap(error_);
        return true;
    }
};
}
