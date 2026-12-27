// Included after the App declaration in main.cpp.
void App::ProjectMenu(){
    HMENU menu=CreatePopupMenu();
    if(!menu)return;
    AppendMenuW(menu,MF_STRING,1,L"Projekt öffnen …\tStrg+O");
    const UINT mode=movie_.path.empty()&&videoAudioPath_.empty()?MF_GRAYED:MF_ENABLED;
    AppendMenuW(menu,mode,2,L"Projekt speichern\tStrg+S");
    AppendMenuW(menu,mode,3,L"Speichern unter …\tStrg+Umschalt+S");
    POINT at{LONG(projectButton_.l*dpiScale_),LONG(projectButton_.b*dpiScale_)};
    ClientToScreen(hwnd_,&at);
    int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,at.x,at.y,0,hwnd_,nullptr);
    DestroyMenu(menu);
    if(choice==1)OpenProject();
    if(choice==2||choice==3)SaveProject(hwnd_,choice==3);
}

static fs::path VideoProjectPath(HWND owner,bool save,const fs::path& initial){
    wchar_t file[32768]{};
    if(save)wcsncpy_s(file,initial.c_str(),_TRUNCATE);
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner=owner;dialog.lpstrFile=file;dialog.nMaxFile=DWORD(std::size(file));
    dialog.lpstrFilter=L"Klanggeist Videoprojekt (*.kgvideo)\0*.kgvideo\0";
    dialog.lpstrDefExt=L"kgvideo";
    dialog.lpstrTitle=save?L"Videoprojekt speichern":L"Videoprojekt öffnen";
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return {};
    fs::path path(file);
    if(_wcsicmp(path.extension().c_str(),L".kgvideo")){
        MessageBoxW(owner,L"Bitte die Dateiendung .kgvideo verwenden.",L"Videoprojekt",MB_ICONWARNING);
        return {};
    }
    return path;
}

VideoProject App::ProjectState(const Cinema* editing,int frame)const{
    const bool song=movie_.path.empty();
    VideoProject p;
    p.job=CinemaJob();
    if(editing)p.job.cinema=*editing;
    if(song){
        p.directory=videoOutputRoot_;p.album=videoAlbumCoverPath_;
        p.images=videoImages_;p.useAll=videoUseAllImages_;
        p.position=int(std::lround(videoPreviewSeconds_*30));
    }else{
        p.directory=movieFolder_;p.in=markIn_;p.out=markOut_;p.position=movieFrame_;
    }
    if(frame>=0)p.position=frame;
    return p;
}

std::string App::EditState()const{
    // Playback and scrubbing alone are not edits.
    return json::Dump(ProjectState(nullptr,0).Encode(),0);
}

bool App::LeaveProject(){
    if(movie_.path.empty()&&videoAudioPath_.empty())return true;
    if(EditState()==savedEdits_)return true;
    int answer=MessageBoxW(hwnd_,L"Änderungen am Videoprojekt vor dem Schließen speichern?",
                           L"Videoprojekt",MB_YESNOCANCEL|MB_ICONQUESTION);
    return answer==IDNO||(answer==IDYES&&SaveProject(hwnd_));
}

bool App::SaveProject(HWND owner,bool saveAs,const Cinema* editing,int frame){
    const bool song=movie_.path.empty();
    if(song&&videoAudioPath_.empty()){
        MessageBoxW(owner,L"Bitte zuerst einen Song oder ein Video laden.",L"Videoprojekt",MB_ICONINFORMATION);
        return false;
    }
    try{
        auto p=ProjectState(editing,frame);
        auto path=projectPath_;
        if(path.empty()||saveAs){
            auto initial=path.empty()?(song?videoAudioPath_:movie_.path).stem().wstring()+L".kgvideo":path.wstring();
            path=VideoProjectPath(owner,true,initial);
        }
        if(path.empty())return false;
        p.Save(path);
        projectPath_=path;
        p.position=0;
        savedEdits_=json::Dump(p.Encode(),0);
        videoExportMessage_=L"Projekt gespeichert · "+path.filename().wstring();
        InvalidateRect(hwnd_,nullptr,FALSE);
        return true;
    }catch(const std::exception& e){
        MessageBoxW(owner,Utf8ToWide(e.what()).c_str(),L"Projekt konnte nicht gespeichert werden",MB_ICONERROR);
        return false;
    }
}

void App::OpenProject(){
    if(videoExporter_->Running()){
        MessageBoxW(hwnd_,L"Bitte den laufenden Export zuerst abschließen.",L"Videoprojekt",MB_ICONINFORMATION);
        return;
    }
    auto path=VideoProjectPath(hwnd_,false,{});
    if(path.empty()||!LeaveProject())return;
    try{
        auto p=VideoProject::Load(path);
        auto& j=p.job;
        bool song=j.movie.path.empty();
        std::unique_ptr<LyricsDocument> lyrics;
        if(song){
            lyrics=std::make_unique<LyricsDocument>();
            std::wstring err;
            if(!lyrics->Load(j.lyricsJsonPath,j.audioPath.parent_path(),err))
                throw std::runtime_error(WideToUtf8(err));
            if(!fs::equivalent(lyrics->AudioPath(),j.audioPath)||lyrics->Duration()<=0||lyrics->Duration()>=1.e7)
                throw std::runtime_error("Song und Lyrics passen nicht mehr zusammen.");
            if(doc_&&doc_->Dirty()){
                MessageBoxW(hwnd_,L"Bitte zuerst die geänderten Lyrics im Lyrics Editor speichern.",L"Videoprojekt",MB_ICONWARNING);
                return;
            }
        }
        StopVideoPreview();
        videoPreviewBitmap_.Reset();previewRenderer_.reset();previewLoadedCover_.clear();
        moviePixels_.clear();movieUndo_.clear();
        movie_=std::move(j.movie);originalMovie_=std::move(p.original);
        movieFolder_=p.directory;markIn_=p.in;markOut_=p.out;movieFrame_=p.position;
        videoPreviewDirty_=true;videoExportState_=ExportState::Idle;videoExportProgress_=0;
        videoOutputPath_.clear();videoAudioPath_.clear();videoLyricsPath_.clear();
        videoCoverPath_.clear();videoAlbumCoverPath_.clear();videoImages_.clear();videoImageProfiles_.clear();
        videoDuration_=videoPreviewSeconds_=0;videoVisualTimeline_={};songCinema_={};
        videoSongStructure_={};videoAudioAnalysis_={};
        if(song){
            doc_=std::move(lyrics);segmentIndex_=songIndex_=-1;segmentScroll_=0;cursorSeconds_=0;
            videoAudioPath_=j.audioPath;videoLyricsPath_=j.lyricsJsonPath;videoDuration_=doc_->Duration();
            videoPreviewSeconds_=std::min(p.position/30.,videoDuration_);
            videoCoverPath_=j.coverPath;videoAlbumCoverPath_=p.album;videoUseAllImages_=p.useAll;
            videoPreset_=j.preset;videoOutputRoot_=p.directory.wstring();
            songCinema_=std::move(j.cinema);
            AnalyzeVideoAudio();
            videoImages_=std::move(p.images);
            videoVisualTimeline_=std::move(j.visualTimeline);
            AnalyzeVideoImages();
        }else RefreshMovie();
        projectPath_=path;savedEdits_=EditState();
        videoExportMessage_=L"Projekt geladen · "+path.filename().wstring();
        InvalidateRect(hwnd_,nullptr,FALSE);
    }catch(const std::exception& e){
        MessageBoxW(hwnd_,Utf8ToWide(e.what()).c_str(),L"Projekt konnte nicht geöffnet werden",MB_ICONERROR);
    }
}
