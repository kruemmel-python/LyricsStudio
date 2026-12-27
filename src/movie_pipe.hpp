#pragma once
#include "ffmpeg_video_exporter.hpp"
#include <thread>
#include <mutex>
namespace kg {
inline std::mutex cinemaLaunchMutex;
class MoviePipe {
    HANDLE process_{}, read_{};
public:
    MoviePipe()=default;
    MoviePipe(const MoviePipe&)=delete;
    ~MoviePipe(){ Close(); }
    void Close(){
        if(process_){
            if(WaitForSingleObject(process_,0)==WAIT_TIMEOUT){TerminateProcess(process_,1);WaitForSingleObject(process_,2000);}
            CloseHandle(process_);
            process_=nullptr;
        }
        if(read_){CloseHandle(read_);read_=nullptr;}
    }
    bool Start(const std::wstring& args,bool probe=false){
        auto exe=FfmpegVideoExporter::FindExecutable(ExeDirectory());
        if(exe.empty()) return false;
        std::lock_guard lock(cinemaLaunchMutex);
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        HANDLE writer{};
        if(!CreatePipe(&read_,&writer,&sa,probe?65536:4194304)) return false;
        SetHandleInformation(read_,HANDLE_FLAG_INHERIT,0);
        STARTUPINFOW si{sizeof(si)};
        si.dwFlags=STARTF_USESTDHANDLES;
        si.hStdOutput=writer;
        si.hStdError=probe?writer:nullptr;
        PROCESS_INFORMATION pi{};
        auto cmd=L"\""+exe.wstring()+L"\" -nostdin -hide_banner "+args;
        BOOL ok=CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
        CloseHandle(writer);
        if(!ok) return false;
        CloseHandle(pi.hThread);
        process_=pi.hProcess;
        return true;
    }
    DWORD Read(void* dst,DWORD size,std::stop_token token,ULONGLONG deadline=0){
        DWORD total=0;
        while(total<size && !token.stop_requested()){
            if(deadline && GetTickCount64()>deadline) break;
            DWORD ready{},got{};
            if(!deadline){
                std::stop_callback cancel(token,[this]{TerminateProcess(process_,1);});
                if(!ReadFile(read_,static_cast<BYTE*>(dst)+total,size-total,&got,nullptr)||!got) break;
                total+=got;
                continue;
            }
            if(!PeekNamedPipe(read_,nullptr,0,nullptr,&ready,nullptr)) break;
            if(!ready){
                if(WaitForSingleObject(process_,2)==WAIT_OBJECT_0){
                    if(!PeekNamedPipe(read_,nullptr,0,nullptr,&ready,nullptr)||!ready) break;
                }
                continue;
            }
            if(!ReadFile(read_,static_cast<BYTE*>(dst)+total,std::min(size-total,ready),&got,nullptr)||!got) break;
            total+=got;
        }
        return total;
    }
};

}
