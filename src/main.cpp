#include "studio_theme.hpp"
#include "audio_player.hpp"
#include "movie_preview.hpp"
#include "cinema_dialog.hpp"
#include "video_project.hpp"
#include "audio_analysis.hpp"
#include "common.hpp"
#include "image_analysis.hpp"
#include "job_controller.hpp"
#include "lyrics_document.hpp"
#include "mini_json.hpp"
#include "video_export_controller.hpp"
#include "resource.h"
#include "production_planner.hpp"
#include "song_structure.hpp"
#include "video_renderer.hpp"
#include "visual_timeline.hpp"
#include "tatarus_visual_brain.hpp"

#include <commdlg.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <cmath>
#include <deque>
#include <memory>
#include <iterator>
#include <set>

using namespace kg;

namespace {

constexpr wchar_t kClassName[] = L"KlanggeistLyricsStudioWindow";
constexpr int kEditId = 1001;

enum class Page { Transcribe, Editor, VideoExport, Settings };
enum class JobStatus { Queued, Running, Done, Skipped, Error };
struct Job { fs::path path; fs::path inputRoot; fs::path outputRoot; fs::path lyricsJsonPath; JobStatus status{JobStatus::Queued}; float progress{}; std::wstring message; };

bool SamePath(const fs::path& left,const fs::path& right){
    if(left.empty()||right.empty())return false;
    std::error_code ec;if(fs::equivalent(left,right,ec))return true;
    return _wcsicmp(left.lexically_normal().c_str(),right.lexically_normal().c_str())==0;
}

bool EnsureWritableDirectory(const fs::path& directory,std::wstring& error){
    std::error_code ec;fs::create_directories(directory,ec);
    if(ec||!fs::is_directory(directory,ec)){error=L"Der Lyrics-Ausgabeordner ist nicht verfügbar: "+directory.wstring();return false;}
    const auto probe=directory/(L".klanggeist-write-test-"+std::to_wstring(GetCurrentProcessId())+L".tmp");
    {std::ofstream out(probe,std::ios::binary|std::ios::trunc);if(!out){error=L"Im Lyrics-Ausgabeordner kann nicht geschrieben werden: "+directory.wstring();return false;}out<<"ok";}
    fs::remove(probe,ec);return true;
}

std::wstring VideoColorHex(const VideoTextColor& color){
    const auto channel=[](float value){return static_cast<unsigned>(std::clamp(std::lround(value*255.0f),0L,255L));};
    wchar_t buffer[8]{};
    swprintf_s(buffer,L"#%02X%02X%02X",channel(color.red),channel(color.green),channel(color.blue));
    return buffer;
}

class App {
public:
    explicit App(HINSTANCE inst) : inst_(inst), worker_(nullptr) {}
    int Run();
private:
    static LRESULT CALLBACK WndProc(HWND,UINT,WPARAM,LPARAM);
    LRESULT Handle(UINT,WPARAM,LPARAM);
    bool Create(); void CreateDevice(); void DiscardDevice(); void Draw(); void Resize();
    void DrawHeader(); void DrawNav(); void DrawTranscribe(); void DrawEditor(); void DrawVideoExport(); void DrawSettings(); void DrawFooter();
    void Fill(FRect,D2D1_COLOR_F,float radius=8); void Stroke(FRect,D2D1_COLOR_F,float width=1,float radius=8); void Text(std::wstring_view,FRect,float,D2D1_COLOR_F,DWRITE_TEXT_ALIGNMENT=DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT=DWRITE_FONT_WEIGHT_NORMAL);
    void Button(std::wstring_view,FRect,bool accent=false,bool danger=false); void Chip(std::wstring_view,FRect,bool active=false); void Progress(FRect,float,D2D1_COLOR_F);
    void OnClick(float x,float y); void OnWheel(short delta,float x,float y); void OnKey(WPARAM key);
    std::optional<fs::path> PickAudioFile(); std::optional<fs::path> PickCoverFile(); std::vector<fs::path> PickImageFiles(); std::optional<fs::path> PickFolder(std::wstring_view title);
    void AddFile(); void AddFolder(); void ScanFolder(const fs::path& root); void ChooseOutput(); void StartQueue(); void StopQueue(); void DispatchNext(); void OnWorker(WorkerEvent*); void AddLog(std::wstring);
    void RefreshLyrics(bool revealNewest=false); void SelectSong(size_t); void SelectSegment(size_t); void CommitEdit(); void SaveDocument(); void PlaySelected(bool before=false); void PlayCursor(); void StopAudio(); void UpdateEditPlacement(); void NextSuspicious();
    Cinema songCinema_;
    FRect cinemaButton_,projectButton_;
    fs::path projectPath_;
    std::string savedEdits_;
    VideoProject ProjectState(const Cinema*,int)const;
    std::string EditState()const;
    bool LeaveProject();
    void ProjectMenu();
    void OpenProject();
    bool SaveProject(HWND owner,bool saveAs=false,const Cinema* editing=nullptr,int frame=-1);
    VideoExportJob CinemaJob()const;void EditCinema();void UploadMovie();
    MovieEdit movie_,originalMovie_;
    MoviePreview moviePreview_;
    std::vector<MovieEdit> movieUndo_;
    std::vector<BYTE> moviePixels_;
    fs::path movieFolder_;
    int movieFrame_{},markIn_{},markOut_{};
    FRect movieLoad_,movieButtons_[22]{};
    void LoadMovie(); void DrawMovie(float W,float H); void RefreshMovie();
    void PollMovie(); void MovieAction(int); void ExportMovie();
    void OpenVideoExportForCurrentSong(); void ChooseVideoCover(); void ChooseVideoAlbumCover(); void ChooseVideoOutput(); void ChooseVideoTextColor(); void StartVideoExport(); void CancelVideoExport(); void OnExport(ExportProgress*);
    void StartVideoPreview(); void StopVideoPreview(); void UpdateVideoPreview(); void AnalyzeVideoAudio(); void AnalyzeVideoImages(); void ApplySmartVisualTimeline(); void ApplyTatarusVisualTimeline(); void ApplyTatarusProduction(); void TrainTatarusBoundary(double seconds); void TrainTatarusStyle(double seconds, bool toggleTransition); void TrainTatarusImage(double seconds); fs::path DiscoverCover(const fs::path& audio,const fs::path& lyrics) const;
    bool PersistTatarusBrain(std::wstring_view context);
    void LoadSettings(); void SaveSettings();

    HINSTANCE inst_{}; HWND hwnd_{},edit_{}; HFONT editFont_{}; float dpiScale_{1};
    ComPtr<ID2D1Factory> d2dFactory_; ComPtr<IDWriteFactory> dwFactory_; ComPtr<ID2D1HwndRenderTarget> rt_; ComPtr<ID2D1SolidColorBrush> brush_; Theme th_;
    Page page_{Page::Transcribe};
    FRect navTrans_,navEdit_,navVideo_,navSettings_,btnFile_,btnFolder_,btnOutput_,btnStart_,btnStop_,btnClear_,modelChip_,deviceChip_,computeChip_,languageChip_,watchChip_,overwriteChip_;
    FRect editorVideo_,editorRefresh_,editorSave_,editorApply_,editorApplyNext_,editorPlay_,editorBefore_,editorStop_,editorNext_,editorSuspicious_,timelineRect_;
    FRect videoPreviewRect_,videoChooseCover_,videoChooseAlbumCover_,videoUseAllImagesChip_,videoChooseOutput_,videoSmartCuts_,videoTatarusCuts_,videoTatarusProduce_,videoExport_,videoCancel_,videoPreviewPlay_,videoPreviewStop_,videoTimeline_;
    FRect videoTextSmaller_,videoTextSize_,videoTextLarger_,videoTextColor_,videoTextHigher_,videoTextPosition_,videoTextLower_;
    std::deque<Job> jobs_; int activeJob_{-1}; int queueScroll_{}; std::wstring outputRoot_; fs::path queueOutputRoot_; std::wstring transcriptionMessage_{L"Bereit"}; std::wstring model_{L"large-v3"},device_{L"cpu"},compute_{L"int8"},language_{L"auto"}; bool watchEnabled_{true}, overwrite_{}; std::optional<fs::path> watchedRoot_;
    std::vector<std::wstring> log_; std::unique_ptr<JobController> worker_; bool backendReady_{};
    std::vector<fs::path> lyricFiles_; std::unique_ptr<LyricsDocument> doc_; std::optional<fs::path> latestLyricsPath_; int songIndex_{-1},segmentIndex_{-1},songScroll_{},segmentScroll_{}; bool onlySuspicious_{}; double cursorSeconds_{}; AudioPlayer audio_;
    AudioAnalysis videoAudioAnalysis_;
    SongStructure videoSongStructure_;
    TatarusVisualBrain tatarusVisualBrain_;
    std::wstring coverRoot_,videoOutputRoot_; fs::path videoAudioPath_,videoLyricsPath_,videoCoverPath_,videoAlbumCoverPath_,videoOutputPath_; std::vector<fs::path> videoImages_; std::vector<VisualImageProfile> videoImageProfiles_; VisualTimeline videoVisualTimeline_; bool videoUseAllImages_{true}; double videoDuration_{},videoPreviewSeconds_{};
    VideoExportPreset videoPreset_{KlanggeistDefaultPreset()}; std::unique_ptr<VideoExportController> videoExporter_; ExportState videoExportState_{ExportState::Idle}; double videoExportProgress_{}; std::wstring videoExportMessage_{L"Bereit"};
    std::unique_ptr<VideoRenderer> previewRenderer_; ComPtr<ID2D1Bitmap> videoPreviewBitmap_; fs::path previewLoadedCover_; std::uint32_t previewWidth_{},previewHeight_{}; bool videoPreviewDirty_{true},videoPreviewPlaying_{}; double videoPreviewStartSeconds_{}; std::chrono::steady_clock::time_point videoPreviewStarted_{};
};

void App::Fill(FRect r,D2D1_COLOR_F c,float radius){brush_->SetColor(c);rt_->FillRoundedRectangle(D2D1::RoundedRect(r.D2D(),radius,radius),brush_.Get());}
void App::Stroke(FRect r,D2D1_COLOR_F c,float width,float radius){brush_->SetColor(c);rt_->DrawRoundedRectangle(D2D1::RoundedRect(r.D2D(),radius,radius),brush_.Get(),width);}
void App::Text(std::wstring_view s,FRect r,float size,D2D1_COLOR_F c,DWRITE_TEXT_ALIGNMENT align,DWRITE_FONT_WEIGHT weight){ComPtr<IDWriteTextFormat> f;dwFactory_->CreateTextFormat(L"Segoe UI",nullptr,weight,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"de-de",f.GetAddressOf());f->SetTextAlignment(align);f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);brush_->SetColor(c);rt_->DrawTextW(s.data(),static_cast<UINT32>(s.size()),f.Get(),r.D2D(),brush_.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);}
void App::Button(std::wstring_view s,FRect r,bool accent,bool danger){auto c=danger?D2D1::ColorF(0.28f,0.07f,0.10f,1):accent?D2D1::ColorF(0.05f,0.22f,0.27f,1):th_.panel2;Fill(r,c,7);Stroke(r,accent?th_.cyan:danger?th_.danger:th_.line,1,7);Text(s,r,13,accent?th_.cyan:danger?th_.danger:th_.text,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_SEMI_BOLD);}
void App::Chip(std::wstring_view s,FRect r,bool active){Fill(r,active?D2D1::ColorF(0.11f,0.17f,0.20f,1):th_.panel2,12);Stroke(r,active?th_.cyan:th_.line,1,12);Text(s,r,12,active?th_.cyan:th_.muted,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_SEMI_BOLD);}
void App::Progress(FRect r,float p,D2D1_COLOR_F c){Fill(r,th_.panel2,3);FRect f=r;f.r=f.l+(f.r-f.l)*Clamp01(p);Fill(f,c,3);}

bool App::Create(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);OleInitialize(nullptr);
    WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=WndProc;wc.hInstance=inst_;wc.lpszClassName=kClassName;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(inst_,MAKEINTRESOURCEW(IDI_APP_ICON));wc.hIconSm=static_cast<HICON>(LoadImageW(inst_,MAKEINTRESOURCEW(IDI_APP_ICON),IMAGE_ICON,16,16,LR_DEFAULTCOLOR));if(!wc.hIcon)wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);if(!wc.hIconSm)wc.hIconSm=wc.hIcon;RegisterClassExW(&wc);
    hwnd_=CreateWindowExW(0,kClassName,L"Klanggeist Lyrics Studio",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1500,900,nullptr,nullptr,inst_,this);if(!hwnd_)return false;
    edit_=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL,0,0,0,0,hwnd_,reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditId)),inst_,nullptr);
    editFont_=CreateFontW(-19,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");SendMessageW(edit_,WM_SETFONT,reinterpret_cast<WPARAM>(editFont_),TRUE);
    worker_=std::make_unique<JobController>(hwnd_);videoExporter_=std::make_unique<VideoExportController>(hwnd_);LoadSettings();{std::wstring brainError;if(!tatarusVisualBrain_.Load(fs::path(ExeDirectory())/L"tatarus_visual_brain.json",brainError)){AddLog(brainError.empty()?L"TATARUS Visual Brain konnte nicht geladen werden.":brainError);}}SetTimer(hwnd_,42,10'000,nullptr);SetTimer(hwnd_,43,33,nullptr);ShowWindow(hwnd_,SW_SHOW);UpdateWindow(hwnd_);return true;
}
int App::Run(){if(!Create())return 1;MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return static_cast<int>(msg.wParam);}
LRESULT CALLBACK App::WndProc(HWND h,UINT m,WPARAM w,LPARAM l){App*self=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(m==WM_NCCREATE){self=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);self->hwnd_=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}return self?self->Handle(m,w,l):DefWindowProcW(h,m,w,l);}

LRESULT App::Handle(UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(hwnd_,&ps);Draw();EndPaint(hwnd_,&ps);return 0;}
    case WM_SIZE:Resize();UpdateEditPlacement();videoPreviewDirty_=true;return 0;
    case WM_GETMINMAXINFO:{auto*mm=reinterpret_cast<MINMAXINFO*>(l);mm->ptMinTrackSize={1200,820};return 0;}
    case WM_DPICHANGED:dpiScale_=HIWORD(w)/96.0f;videoPreviewDirty_=true;return 0;
    case WM_LBUTTONDOWN:OnClick(GET_X_LPARAM(l)/dpiScale_,GET_Y_LPARAM(l)/dpiScale_);return 0;
    case WM_MOUSEWHEEL:{POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(hwnd_,&p);OnWheel(GET_WHEEL_DELTA_WPARAM(w),p.x/dpiScale_,p.y/dpiScale_);return 0;}
    case WM_RBUTTONDOWN:{const float x=GET_X_LPARAM(l)/dpiScale_,y=GET_Y_LPARAM(l)/dpiScale_;if(movie_.path.empty()&&page_==Page::VideoExport&&videoTimeline_.Contains(x,y)&&videoDuration_>0){const double clicked=videoDuration_*std::clamp((x-videoTimeline_.l)/(videoTimeline_.r-videoTimeline_.l),0.f,1.f);TrainTatarusImage(clicked);}return 0;}
    case WM_KEYDOWN:OnKey(w);return 0;
    case WM_TIMER:
        if(w==42&&watchEnabled_&&watchedRoot_){const auto before=jobs_.size();ScanFolder(*watchedRoot_);if(jobs_.size()>before){AddLog(L"Watch: neue Audiodatei(en) erkannt.");if(worker_&&worker_->Running()&&backendReady_&&activeJob_<0)DispatchNext();else if(!worker_||!worker_->Running())StartQueue();}}
        if(w==43&&(!movie_.path.empty()||songCinema_.Active())){PollMovie();return 0;}
        if(w==43&&videoPreviewPlaying_){const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-videoPreviewStarted_).count();videoPreviewSeconds_=videoPreviewStartSeconds_+elapsed;if(videoPreviewSeconds_>=videoDuration_){videoPreviewSeconds_=videoDuration_;StopVideoPreview();}videoPreviewDirty_=true;InvalidateRect(hwnd_,nullptr,FALSE);}
        return 0;
    case WM_KG_WORKER_EVENT:OnWorker(reinterpret_cast<WorkerEvent*>(l));return 0;
    case WM_KG_EXPORT_EVENT:OnExport(reinterpret_cast<ExportProgress*>(l));return 0;
    case WM_CTLCOLOREDIT:{HDC dc=reinterpret_cast<HDC>(w);SetTextColor(dc,RGB(235,238,244));SetBkColor(dc,RGB(21,23,28));static HBRUSH b=CreateSolidBrush(RGB(21,23,28));return reinterpret_cast<LRESULT>(b);}
    case WM_CLOSE:if(!LeaveProject())return 0;break;
    case WM_DESTROY:SaveSettings();PersistTatarusBrain(L"Programmende");if(worker_)worker_->Stop();if(videoExporter_)videoExporter_->Cancel();audio_.Stop();if(editFont_)DeleteObject(editFont_);DiscardDevice();OleUninitialize();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd_,m,w,l);
}
void App::CreateDevice(){if(!d2dFactory_)D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2dFactory_.GetAddressOf());if(!dwFactory_)DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dwFactory_.GetAddressOf()));if(!rt_){RECT rc;GetClientRect(hwnd_,&rc);D2D1_SIZE_U sz{static_cast<UINT32>(rc.right),static_cast<UINT32>(rc.bottom)};d2dFactory_->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),D2D1::HwndRenderTargetProperties(hwnd_,sz),rt_.GetAddressOf());if(rt_)rt_->CreateSolidColorBrush(th_.text,brush_.GetAddressOf());}}
void App::DiscardDevice(){videoPreviewBitmap_.Reset();videoPreviewDirty_=true;brush_.Reset();rt_.Reset();}
void App::Resize(){if(rt_){RECT rc;GetClientRect(hwnd_,&rc);rt_->Resize(D2D1::SizeU(rc.right,rc.bottom));}InvalidateRect(hwnd_,nullptr,FALSE);}

void App::Draw(){CreateDevice();if(!rt_)return;RECT rc;GetClientRect(hwnd_,&rc);dpiScale_=GetDpiForWindow(hwnd_)/96.0f;rt_->SetDpi(96*dpiScale_,96*dpiScale_);const float W=rc.right/dpiScale_;rt_->BeginDraw();rt_->Clear(th_.bg);
    // dezente Klangwelle im Hintergrund
    brush_->SetColor(D2D1::ColorF(0.07f,0.14f,0.17f,0.45f));for(int i=0;i<80;++i){float x=210.f+i*(W-230.f)/80.f;float amp=8.f+18.f*std::abs(std::sin(i*0.37f));rt_->DrawLine(D2D1::Point2F(x,93-amp),D2D1::Point2F(x,93+amp),brush_.Get(),1);}
    DrawHeader();DrawNav();if(page_==Page::Transcribe)DrawTranscribe();else if(page_==Page::Editor)DrawEditor();else if(page_==Page::VideoExport)DrawVideoExport();else DrawSettings();DrawFooter();HRESULT hr=rt_->EndDraw();if(hr==D2DERR_RECREATE_TARGET)DiscardDevice();}
void App::DrawHeader(){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_;Fill({18,16,W-18,78},D2D1::ColorF(0.04f,0.045f,0.054f,0.98f),12);Stroke({18,16,W-18,78},th_.line,1,12);Text(L"KG",{35,23,92,69},26,th_.cyan,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_BOLD);Text(L"KLANGGEIST",{100,22,300,49},21,th_.text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);Text(L"LYRICS STUDIO // LOCAL WHISPER LAB",{100,48,420,68},10,th_.muted);Text(L"Gedanke → Klang → Text",{W-330,25,W-40,65},13,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING,DWRITE_FONT_WEIGHT_SEMI_BOLD);}
void App::DrawNav(){RECT rc;GetClientRect(hwnd_,&rc);float H=rc.bottom/dpiScale_;Fill({18,92,186,H-42},th_.panel,12);navTrans_={30,112,174,154};navEdit_={30,163,174,205};navVideo_={30,214,174,256};navSettings_={30,265,174,307};auto nav=[&](std::wstring_view t,FRect r,Page p){if(page_==p){Fill(r,D2D1::ColorF(0.06f,0.20f,0.24f,1),8);Stroke(r,th_.cyan,1,8);}Text(t,r,13,page_==p?th_.cyan:th_.muted,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_SEMI_BOLD);};nav(L"TRANSKRIBIEREN",navTrans_,Page::Transcribe);nav(L"LYRICS EDITOR",navEdit_,Page::Editor);nav(L"VIDEO EDITOR",navVideo_,Page::VideoExport);nav(L"SETTINGS",navSettings_,Page::Settings);std::wstring backend=L"OFFLINE";D2D1_COLOR_F statusColor=th_.muted;if(backendReady_){backend=L"WHISPER BEREIT";statusColor=th_.ok;}else if(worker_&&worker_->Running()){backend=L"MODELL LÄDT";statusColor=th_.warn;}Text(backend,{30,H-105,174,H-80},11,statusColor,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_BOLD);Text(L"Native Win32 UI",{30,H-78,174,H-55},10,th_.muted,DWRITE_TEXT_ALIGNMENT_CENTER);}
void App::DrawTranscribe(){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_,H=rc.bottom/dpiScale_;float x=204;
    Text(L"WHISPER TRANSCRIPTION",{x,96,W-30,126},18,th_.text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);Text(L"Einzeldatei oder kompletter Ordner – rekursiv, automatisch, wiederaufnehmbar.",{x,124,W-30,150},11,th_.muted);
    btnFile_={x,162,x+145,202};btnFolder_={x+157,162,x+315,202};btnOutput_={x+327,162,x+495,202};btnStart_={W-300,162,W-180,202};btnStop_={W-168,162,W-50,202};Button(L"+ DATEI",btnFile_);Button(L"+ ORDNER",btnFolder_);Button(L"AUSGABE",btnOutput_);Button(L"START",btnStart_,true);Button(L"STOP",btnStop_,false,true);
    modelChip_={x,215,x+150,244};deviceChip_={x+160,215,x+275,244};computeChip_={x+285,215,x+405,244};languageChip_={x+415,215,x+535,244};watchChip_={x+545,215,x+660,244};overwriteChip_={x+670,215,x+820,244};Chip(L"MODEL  "+model_,modelChip_,true);Chip(L"DEVICE  "+device_,deviceChip_);Chip(L"PRECISION  "+compute_,computeChip_);Chip(L"LANG  "+language_,languageChip_);Chip(watchEnabled_?L"WATCH  ON":L"WATCH  OFF",watchChip_,watchEnabled_);Chip(overwrite_?L"OVERWRITE":L"SKIP AKTUELL",overwriteChip_,overwrite_);
    Text(L"Ausgabe: "+outputRoot_,{x+830,210,W-40,248},10,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING);
    Fill({x,260,W-30,H-122},th_.panel,10);Stroke({x,260,W-30,H-122},th_.line,1,10);Text(L"QUEUE",{x+16,270,x+100,296},11,th_.muted,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);Text(L"STATUS",{W-330,270,W-250,296},10,th_.muted,DWRITE_TEXT_ALIGNMENT_CENTER);Text(L"PROGRESS",{W-225,270,W-55,296},10,th_.muted,DWRITE_TEXT_ALIGNMENT_CENTER);
    const float rowH=46;int visible=std::max(1,int((H-430)/rowH));int start=std::clamp(queueScroll_,0,std::max(0,int(jobs_.size())-visible));for(int n=0;n<visible&&start+n<int(jobs_.size());++n){int i=start+n;const auto&j=jobs_[i];float y=302+n*rowH;Fill({x+10,y,W-40,y+39},i==activeJob_?D2D1::ColorF(0.07f,0.12f,0.14f,1):th_.panel2,6);Text(j.path.filename().wstring(),{x+24,y,W-350,y+39},12,th_.text);std::wstring st=L"WARTET";D2D1_COLOR_F sc=th_.muted;if(j.status==JobStatus::Running){st=L"LÄUFT";sc=th_.cyan;}else if(j.status==JobStatus::Done){st=L"FERTIG";sc=th_.ok;}else if(j.status==JobStatus::Skipped){st=L"SKIP";sc=th_.warn;}else if(j.status==JobStatus::Error){st=L"FEHLER";sc=th_.danger;}Text(st,{W-335,y,W-245,y+39},10,sc,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_BOLD);Progress({W-225,y+16,W-55,y+23},j.progress,j.status==JobStatus::Error?th_.danger:th_.cyan);}
    btnClear_={x,H-108,x+120,H-73};Button(L"QUEUE LEEREN",btnClear_);std::wstring summary=L"Jobs: "+std::to_wstring(jobs_.size());if(activeJob_>=0)summary+=L"   //   aktiv: "+jobs_[activeJob_].path.filename().wstring();Text(transcriptionMessage_,{x+140,H-116,W-40,H-92},9,th_.cyan,DWRITE_TEXT_ALIGNMENT_TRAILING);Text(summary,{x+140,H-92,W-40,H-70},10,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING);
}
void App::DrawEditor(){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_,H=rc.bottom/dpiScale_;float x=204;Text(L"LYRICS REVIEW",{x,96,W-30,126},18,th_.text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);Text(L"Segment anklicken → Stelle hören → Text korrigieren → TXT/LRC/SRT/JSON gemeinsam speichern.",{x,124,W-30,150},11,th_.muted);
    editorVideo_={W-466,105,W-306,140};editorRefresh_={W-296,105,W-176,140};editorSave_={W-166,105,W-46,140};Button(L"VIDEO ERSTELLEN",editorVideo_);Button(L"REFRESH",editorRefresh_);Button(L"SPEICHERN",editorSave_,true);
    float listW=250,segW=std::max(400.f,(W-x-listW-390));FRect songs{x,162,x+listW,H-78};FRect segs{x+listW+12,162,x+listW+12+segW,H-78};FRect editp{segs.r+12,162,W-30,H-78};Fill(songs,th_.panel,10);Fill(segs,th_.panel,10);Fill(editp,th_.panel,10);Stroke(songs,th_.line,1,10);Stroke(segs,th_.line,1,10);Stroke(editp,th_.line,1,10);Text(L"SONGS ("+std::to_wstring(lyricFiles_.size())+L")",{songs.l+12,songs.t+8,songs.r-12,songs.t+34},10,th_.muted);Text(L"SEGMENTS",{segs.l+12,segs.t+8,segs.r-12,segs.t+34},10,th_.muted);
    int songVisible=std::max(1,int((songs.b-songs.t-48)/38));int ss=std::clamp(songScroll_,0,std::max(0,int(lyricFiles_.size())-songVisible));for(int n=0;n<songVisible&&ss+n<int(lyricFiles_.size());++n){int i=ss+n;float y=songs.t+38+n*38;FRect r{songs.l+8,y,songs.r-8,y+32};if(i==songIndex_)Fill(r,D2D1::ColorF(0.06f,0.20f,0.24f,1),6);auto relative=lyricFiles_[i].lexically_relative(fs::path(outputRoot_));auto name=(relative.empty()?lyricFiles_[i].filename():relative).wstring();if(name.ends_with(L".lyrics.json"))name.resize(name.size()-12);Text(name,{r.l+8,r.t,r.r-6,r.b},11,i==songIndex_?th_.cyan:th_.text);}
    if(doc_){const auto&v=doc_->Segments();std::vector<int> indices;indices.reserve(v.size());for(int i=0;i<int(v.size());++i)if(!onlySuspicious_||v[i].Suspicious())indices.push_back(i);int visible=std::max(1,int((segs.b-segs.t-48)/42));int start=std::clamp(segmentScroll_,0,std::max(0,int(indices.size())-visible));for(int n=0;n<visible&&start+n<int(indices.size());++n){int i=indices[start+n];const auto&s=v[i];float y=segs.t+38+n*42;FRect r{segs.l+8,y,segs.r-8,y+36};if(i==segmentIndex_)Fill(r,D2D1::ColorF(0.07f,0.13f,0.16f,1),5);Text(FormatTime(s.start),{r.l+8,r.t,r.l+73,r.b},9,s.Suspicious()?th_.warn:th_.muted);Text(s.text,{r.l+80,r.t,r.r-8,r.b},10,i==segmentIndex_?th_.cyan:th_.text);}
        Text(doc_->RelativeName(),{editp.l+14,editp.t+10,editp.r-14,editp.t+38},12,th_.text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_SEMI_BOLD);if(segmentIndex_>=0&&segmentIndex_<int(v.size())){const auto&s=v[segmentIndex_];Text(FormatTime(s.start,true)+L"  →  "+FormatTime(s.end,true),{editp.l+14,editp.t+38,editp.r-14,editp.t+64},10,th_.muted);if(s.Suspicious())Text(L"PRÜFEN: "+s.SuspicionReason(),{editp.l+14,editp.t+62,editp.r-14,editp.t+88},10,th_.warn);}
    } else Text(L"Noch keine Lyrics geladen.",{segs.l+20,segs.t+60,segs.r-20,segs.t+100},11,th_.muted);
    float bx=editp.l+14,by=editp.t+290;editorApply_={bx,by,bx+120,by+34};editorApplyNext_={bx+128,by,editp.r-14,by+34};Button(L"ÜBERNEHMEN",editorApply_);Button(L"ÜBERNEHMEN + NÄCHSTE",editorApplyNext_,true);
    by+=46;editorPlay_={bx,by,bx+105,by+34};editorBefore_={bx+113,by,bx+235,by+34};editorStop_={bx+243,by,bx+330,by+34};Button(L"▶ SEGMENT",editorPlay_,true);Button(L"▶ -5 SEK",editorBefore_);Button(L"■ STOP",editorStop_);
    by+=48;timelineRect_={bx,by,editp.r-14,by+18};Fill(timelineRect_,th_.panel2,5);if(doc_&&doc_->Duration()>0){float p=Clamp01(static_cast<float>(cursorSeconds_/doc_->Duration()));FRect f=timelineRect_;f.r=f.l+(f.r-f.l)*p;Fill(f,th_.violet,5);float px=timelineRect_.l+(timelineRect_.r-timelineRect_.l)*p;Fill({px-3,timelineRect_.t-5,px+3,timelineRect_.b+5},th_.cyan,3);}Text(doc_?FormatTime(cursorSeconds_):L"00:00",{timelineRect_.l,timelineRect_.b+5,timelineRect_.r,timelineRect_.b+29},10,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING);
    by+=54;editorNext_={bx,by,bx+175,by+34};editorSuspicious_={bx+185,by,editp.r-14,by+34};Button(L"NÄCHSTE PRÜFSTELLE",editorNext_);Chip(onlySuspicious_?L"✓ NUR PRÜFSTELLEN":L"ALLE SEGMENTE",editorSuspicious_,onlySuspicious_);
    UpdateEditPlacement();
}
#include "video_project_ui.inl"
VideoExportJob App::CinemaJob()const{
    VideoExportJob job;
    job.preset=videoPreset_;
    if(!movie_.path.empty()){
        job.movie=movie_;
        job.cinema=movie_.cinema;
        job.cinema.cuts.clear();
        int at=0;
        for(auto span:movie_.spans){
            if(at)job.cinema.cuts.push_back(at/30.);
            at+=span.end-span.first;
        }
    }else{
        job.audioPath=videoAudioPath_;job.lyricsJsonPath=videoLyricsPath_;
        job.coverPath=videoCoverPath_;job.visualTimeline=videoVisualTimeline_;
        if(job.visualTimeline.Empty())job.visualTimeline=BuildEvenVisualTimeline(videoImages_,videoDuration_);
        job.cinema=songCinema_;
        job.cinema.sections.clear();job.cinema.cuts.clear();
        for(auto& s:videoSongStructure_.sections)job.cinema.sections.push_back({s.start,s.end,int(s.type)});
        for(auto& clip:job.visualTimeline.clips)if(clip.start>0)job.cinema.cuts.push_back(clip.start);
    }
    return job;
}
void App::EditCinema(){
    const bool song=movie_.path.empty();
    if(song&&(!doc_||videoAudioPath_.empty()||videoImages_.empty())){
        MessageBoxW(hwnd_,L"Bitte zuerst ein Video laden oder im Lyrics Editor einen Song öffnen und Bilder wählen.",
                    L"Cinema Studio",MB_ICONINFORMATION);return;
    }
    StopVideoPreview();
    CinemaDialog editor;
    editor.OnSave([this,song](HWND owner,const Cinema& state,int frame){
        if(!SaveProject(owner,false,&state,frame))return false;
        if(song){songCinema_=state;videoPreviewSeconds_=frame/30.;}
        else {movieUndo_.push_back(movie_);movie_.cinema=state;movieFrame_=frame;}
        return true;
    });
    Cinema result;
    if(editor.Edit(hwnd_,CinemaJob(),song?doc_.get():nullptr,song?int(std::lround(videoPreviewSeconds_*30)):movieFrame_,result)){
        if(song)songCinema_=std::move(result);
        else{movieUndo_.push_back(movie_);movie_.cinema=std::move(result);}
        videoExportMessage_=L"Cinema Studio · Änderungen übernommen";
    }
    if(song){videoPreviewDirty_=true;videoPreviewBitmap_.Reset();moviePixels_.clear();}
    else RefreshMovie();
    InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::UploadMovie(){
    if(!videoPreviewBitmap_&&!moviePixels_.empty()){
        const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE));
        rt_->CreateBitmap(D2D1::SizeU(768,432),moviePixels_.data(),768*4,props,videoPreviewBitmap_.GetAddressOf());
    }
}

void App::LoadMovie(){
    if(videoExporter_->Running()) return;
    if(videoPreviewPlaying_) StopVideoPreview();
    ComPtr<IFileOpenDialog> dialog;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(dialog.GetAddressOf())))) return;
    COMDLG_FILTERSPEC types[]={{L"Video",L"*.mp4;*.mov;*.m4v;*.mkv;*.webm;*.avi;*.wmv;*.mts;*.m2ts;*.mpg;*.mpeg"},{L"Alle Dateien",L"*.*"}};
    dialog->SetFileTypes(2,types);
    if(FAILED(dialog->Show(hwnd_))) return;
    ComPtr<IShellItem> item;
    PWSTR name{};
    if(FAILED(dialog->GetResult(item.GetAddressOf())) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH,&name))) return;
    MovieEdit next;
    next.path=name;
    CoTaskMemFree(name);
    if(!ProbeMovie(next)){
        MessageBoxW(hwnd_,L"FFmpeg konnte keine Videospur mit gültiger Dauer öffnen.",L"Video laden",MB_ICONERROR);
        return;
    }
    if(!LeaveProject())return;
    StopVideoPreview();
    moviePixels_.clear();
    projectPath_.clear();movie_=next;
    originalMovie_=next;
    movieUndo_.clear();
    movieFrame_=markIn_=0;
    markOut_=movie_.Frames();
    movieFolder_=videoOutputRoot_.empty()?movie_.path.parent_path():fs::path(videoOutputRoot_);
    videoExportProgress_=0;
    videoExportState_=ExportState::Idle;
    savedEdits_=EditState();
    videoExportMessage_=L"IN und OUT setzen, dann Auswahl behalten oder ausschneiden.";
    videoPreviewBitmap_.Reset();
    RefreshMovie();
}

void App::RefreshMovie(){
    StopVideoPreview();
    movieFrame_=std::clamp(movieFrame_,0,movie_.Frames());
    moviePreview_.Start(CinemaJob(),nullptr,movieFrame_,false);
    InvalidateRect(hwnd_,nullptr,FALSE);
}

void App::PollMovie(){
    int frame{};
    bool done{};
    std::wstring error;
    std::vector<BYTE> pixels;
    if(!moviePreview_.Poll(pixels,frame,done,error)) return;
    if(!pixels.empty()){
        moviePixels_=std::move(pixels);
        videoPreviewBitmap_.Reset();
        if(videoPreviewPlaying_){
            if(movie_.path.empty())videoPreviewSeconds_=frame/30.;
            else movieFrame_=frame;
        }
    }
    if(!error.empty()) videoExportMessage_=error;
    if(done){
        if(videoPreviewPlaying_ && error.empty()){
            if(movie_.path.empty())videoPreviewSeconds_=videoDuration_;
            else movieFrame_=movie_.Frames();
        }
        videoPreviewPlaying_=false;
    }
    InvalidateRect(hwnd_,nullptr,FALSE);
}

void App::DrawMovie(float W,float H){
    const float left=204,right=W-30,split=right-360;
    const float l=split+16,r=right-16,mid=(l+r)/2;
    const float bottom=H-78;
    Fill({split,162,right,bottom},th_.panel,10);
    const float w=std::min(split-left-18,(bottom-318)*16/9);
    const float x=(left+split-18-w)/2;
    videoPreviewRect_={x,162,x+w,162+w*9/16};
    Fill(videoPreviewRect_,D2D1::ColorF(0,0,0),4);
    UploadMovie();
    if(videoPreviewBitmap_) rt_->DrawBitmap(videoPreviewBitmap_.Get(),videoPreviewRect_.D2D());
    float y=videoPreviewRect_.b+12;
    auto button=[&](int i,std::wstring label,float a,float b,bool active=false){
        movieButtons_[i]={a,y,b,y+30};
        Button(label,movieButtons_[i],active);
    };
    button(0,videoPreviewPlaying_?L"PAUSE":L"▶ PLAY",left,left+94,true);
    button(1,L"|◀",left+100,left+144);
    button(2,L"◀",left+150,left+194);
    button(3,L"▶",left+200,left+244);
    Text(FormatTime(movieFrame_/30.0,true)+L" / "+FormatTime(movie_.Duration(),true),
        {left+248,y,split-18,y+30},11,th_.text,DWRITE_TEXT_ALIGNMENT_TRAILING);
    y+=42;
    videoTimeline_={left,y,split-18,y+26};
    Fill(videoTimeline_,th_.panel2,4);
    auto pos=[&](int frame){return left+(split-18-left)*static_cast<float>(frame)/static_cast<float>(movie_.Frames());};
    Fill({pos(markIn_),y,pos(markOut_),y+26},D2D1::ColorF(th_.cyan.r,th_.cyan.g,th_.cyan.b,0.35f),3);
    int end=0;
    for(auto span:movie_.spans){
        end+=span.end-span.first;
        Fill({pos(end)-1,y+15,pos(end)+1,y+26},th_.violet,0);
    }
    Fill({pos(movieFrame_)-2,y-4,pos(movieFrame_)+2,y+30},th_.text,1);
    Text(L"Klick = Position   ·   ← / → Einzelbild   ·   I / O Marken   ·   Leertaste = Play / Pause",
         {left,y+30,split-18,y+54},10,th_.muted);
    y+=60;
    const float third=(split-18-left)/3;
    button(19,L"FEUER",left,left+third-4,movie_.cinema.layers[Fire].enabled);
    button(20,L"NEBEL",left+third+2,left+2*third-2,movie_.cinema.layers[Fog].enabled);
    button(21,L"GLITZER",left+2*third+4,split-18,movie_.cinema.layers[Glitter].enabled);
    y=172;
    Text(movie_.path.filename().wstring(),{l,y,r,y+22},12,th_.text);y+=26;
    button(4,L"IN  "+FormatTime(markIn_/30.0,true),l,mid-4);
    button(5,L"OUT  "+FormatTime(markOut_/30.0,true),mid+4,r);
    y+=36;
    button(6,L"NUR AUSWAHL",l,mid-4);
    button(7,L"AUSSCHNEIDEN",mid+4,r);
    y+=36;
    button(8,L"RÜCKGÄNGIG",l,mid-4,!movieUndo_.empty());
    button(9,L"ORIGINAL",mid+4,r);
    y+=38;
    Text(movie_.audio?std::wstring(L"TON  ·  ")+(movie_.cinema.gainDb>0?L"+":L"")+std::to_wstring(movie_.cinema.gainDb)+L" dB":L"KEINE TONSPUR",{l,y,mid,y+30},10,th_.muted);
    if(movie_.audio){
        button(10,L"−",mid-28,mid+10);button(11,L"+",mid+16,mid+54);
        button(12,L"STUMM",mid+60,r,movie_.cinema.mute);
    }
    y+=38;
    button(13,L"SCHWARZWEISS",l,mid-4,movie_.cinema.layers[Mono].enabled);
    button(14,L"LEBENDIG",mid+4,r,movie_.cinema.layers[Vivid].enabled);
    y+=36;
    button(15,L"VIGNETTE",l,mid-4,movie_.cinema.layers[Vignette].enabled);
    button(16,L"SPIEGELN",mid+4,r,movie_.cinema.layers[Mirror].enabled);
    y+=36;
    button(17,L"EIN- / AUSBLENDEN",l,r,movie_.cinema.layers[Fade].enabled);
    y+=40;
    button(18,L"VIDEO-ORDNER",l,r);
    y+=34;
    Text(movieFolder_.wstring(),{l,y,r,y+22},10,th_.muted);y+=24;
    Text(L"FAST FFmpeg  ·  MP4  ·  30 FPS",{l,y,r,y+22},10,th_.cyan);y+=24;
    Text(videoExportMessage_,{l,y,r,y+40},10,th_.text);
    Progress({l,y+44,r,y+52},static_cast<float>(videoExportProgress_),th_.cyan);
}

void App::MovieAction(int i){
    if(i==0){
        if(videoPreviewPlaying_) StopVideoPreview(); else StartVideoPreview();
        return;
    }
    if(i==18){
        if(auto folder=PickFolder(L"Video-Ausgabeordner auswählen")) movieFolder_=*folder;
        return;
    }
    if(i>=10 && i<=12 && !movie_.audio) return;
    if(i==4 || i==5){
        videoExportMessage_=L"Auswahl mit NUR AUSWAHL oder AUSSCHNEIDEN anwenden.";
        if(i==4 && movieFrame_<markOut_) markIn_=movieFrame_;
        else if(i==5 && movieFrame_>markIn_) markOut_=movieFrame_;
        else videoExportMessage_=L"IN muss vor OUT liegen.";
        return;
    }
    if(i==1) movieFrame_=0;
    else if(i==2) --movieFrame_;
    else if(i==3) ++movieFrame_;
    else if(i==8){
        if(movieUndo_.empty()) return;
        movie_=movieUndo_.back();
        movieUndo_.pop_back();
        markIn_=0;markOut_=movie_.Frames();
    }else{
        auto next=movie_;
        switch(i){
        case 6:case 7:
            if(!next.Cut(markIn_,markOut_,i==6)){
                videoExportMessage_=L"Teilbereich wählen (max. 100 Abschnitte).";
                return;
            }
            movieFrame_=i==6?0:markIn_;
            markIn_=0;markOut_=next.Frames();
            break;
        case 9:next=originalMovie_;movieFrame_=markIn_=0;markOut_=next.Frames();break;
        case 10:next.cinema.gainDb=std::max(-60,next.cinema.gainDb-1);next.cinema.mute=false;break;
        case 11:next.cinema.gainDb=std::min(MovieEdit::maxGainDb,next.cinema.gainDb+1);next.cinema.mute=false;break;
        case 12:next.cinema.mute=!next.cinema.mute;break;
        case 13:next.cinema.Toggle(Mono);break;
        case 14:next.cinema.Toggle(Vivid);break;
        case 15:next.cinema.Toggle(Vignette);break;
        case 16:next.cinema.Toggle(Mirror);break;
        case 19:next.cinema.Toggle(Fire);break;
        case 20:next.cinema.Toggle(Fog);break;
        case 21:next.cinema.Toggle(Glitter);break;
        case 17:next.cinema.Toggle(Fade);break;
        default:return;
        }
        movieUndo_.push_back(movie_);
        movie_=std::move(next);
        if(!videoExporter_->Running()) videoExportMessage_=L"Änderung übernommen · "+FormatTime(movie_.Duration(),true);
    }
    if(videoPreviewPlaying_ && i>=10) StartVideoPreview();
    else RefreshMovie();
}

void App::ExportMovie(){
    if(videoExporter_->Running()) return;
    StopVideoPreview();
    auto job=CinemaJob();
    const auto base=movie_.path.stem().wstring()+L"_bearbeitet";
    job.outputPath=movieFolder_/(base+L".mp4");
    std::error_code ec;
    for(int n=2;fs::exists(job.outputPath,ec);++n)
        job.outputPath=movieFolder_/(base+L"_"+std::to_wstring(n)+L".mp4");
    std::wstring error;
    if(!videoExporter_->Start(std::move(job),error)) MessageBoxW(hwnd_,error.c_str(),L"Videoexport",MB_ICONERROR);
}

void App::DrawVideoExport(){
    RECT rc;GetClientRect(hwnd_,&rc);const float W=rc.right/dpiScale_,H=rc.bottom/dpiScale_;const float x=204;
    Text(L"VIDEO EDITOR",{x,96,W-30,126},18,th_.text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);
    Text(movie_.path.empty()?L"Song & Bilder":L"FAST FFmpeg · Videoschnitt",{x,124,W-30,150},11,th_.muted);
    videoCancel_={W-328,105,W-208,140};videoExport_={W-198,105,W-46,140};Button(L"ABBRECHEN",videoCancel_,false,true);Button(L"EXPORTIEREN",videoExport_,true);

    projectButton_={W-794,105,W-676,140};
    Button(L"PROJEKT ▾",projectButton_,!projectPath_.empty());
    cinemaButton_={W-666,105,W-510,140};
    Button(L"CINEMA STUDIO",cinemaButton_,movie_.path.empty()?songCinema_.Active():movie_.cinema.Active());
    movieLoad_={W-500,105,W-338,140};
    Button(L"VIDEO LADEN",movieLoad_,movie_.path.empty());
    if(!movie_.path.empty()){DrawMovie(W,H);return;}
    const float sideWidth=420.0f;const float rightX=W-sideWidth-30.0f;const float availableW=rightX-x-18.0f;const float availableH=H-330.0f;
    const float previewW=std::max(320.0f,std::min(availableW,availableH*16.0f/9.0f));const float previewH=previewW*9.0f/16.0f;const float previewLeft=x+(availableW-previewW)*0.5f;
    videoPreviewRect_={previewLeft,162,previewLeft+previewW,162+previewH};Fill(videoPreviewRect_,D2D1::ColorF(0.015f,0.018f,0.023f,1),8);Stroke(videoPreviewRect_,th_.line,1,8);
    if(songCinema_.Active() && doc_ && !videoImages_.empty()){
        if(videoPreviewDirty_){
            videoPreviewDirty_=false;
            moviePreview_.Start(CinemaJob(),doc_.get(),int(videoPreviewSeconds_*30),videoPreviewPlaying_);
        }
        UploadMovie();
    }else if(videoPreviewDirty_)UpdateVideoPreview();
    if(videoPreviewBitmap_)rt_->DrawBitmap(videoPreviewBitmap_.Get(),videoPreviewRect_.D2D(),1.0f,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);else Text(videoImages_.empty()?L"BILDER WÄHLEN":L"VORSCHAU WIRD VORBEREITET",videoPreviewRect_,14,th_.muted,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_SEMI_BOLD);

    const float controlsY=videoPreviewRect_.b+18;videoPreviewPlay_={videoPreviewRect_.l,controlsY,videoPreviewRect_.l+105,controlsY+34};videoPreviewStop_={videoPreviewRect_.l+113,controlsY,videoPreviewRect_.l+205,controlsY+34};Button(videoPreviewPlaying_?L"▶ LÄUFT":L"▶ PLAY",videoPreviewPlay_,videoPreviewPlaying_);Button(L"■ STOP",videoPreviewStop_);
    videoTimeline_={videoPreviewRect_.l+220,controlsY+4,videoPreviewRect_.r,controlsY+29};Fill(videoTimeline_,th_.panel2,5);
    if(videoDuration_>0&&!videoAudioAnalysis_.Empty()){const float mid=(videoTimeline_.t+videoTimeline_.b)*0.5f;const float half=(videoTimeline_.b-videoTimeline_.t)*0.43f;const size_t bars=std::max<size_t>(1,static_cast<size_t>(videoTimeline_.r-videoTimeline_.l));for(size_t bx=0;bx<bars;++bx){const size_t idx=std::min(videoAudioAnalysis_.envelope.size()-1,bx*videoAudioAnalysis_.envelope.size()/bars);const float a=Clamp01(videoAudioAnalysis_.envelope[idx].rms*5.5f);const float px=videoTimeline_.l+static_cast<float>(bx);Fill({px,mid-half*a,px+1.0f,mid+half*a},D2D1::ColorF(th_.muted.r,th_.muted.g,th_.muted.b,0.55f),0);}}
    if(videoDuration_>0&&!videoSongStructure_.Empty()){for(const auto&section:videoSongStructure_.sections){const float sl=videoTimeline_.l+(videoTimeline_.r-videoTimeline_.l)*Clamp01(static_cast<float>(section.start/videoDuration_));const float sr=videoTimeline_.l+(videoTimeline_.r-videoTimeline_.l)*Clamp01(static_cast<float>(section.end/videoDuration_));const auto c=section.type==SongSectionType::Chorus?th_.violet:section.type==SongSectionType::Bridge?th_.warn:section.type==SongSectionType::Intro||section.type==SongSectionType::Outro?th_.muted:th_.cyan;Fill({sl,videoTimeline_.t,sr,videoTimeline_.t+2},c,0);}}
    if(videoDuration_>0&&!videoVisualTimeline_.Empty()){for(size_t i=0;i<videoVisualTimeline_.clips.size();++i){const auto&c=videoVisualTimeline_.clips[i];const float l=videoTimeline_.l+(videoTimeline_.r-videoTimeline_.l)*Clamp01(static_cast<float>(c.start/videoDuration_));const float r=videoTimeline_.l+(videoTimeline_.r-videoTimeline_.l)*Clamp01(static_cast<float>(c.end/videoDuration_));Fill({l+1,videoTimeline_.b-5,r-1,videoTimeline_.b-1},i%2==0?th_.cyan:th_.violet,2);}}
    if(videoDuration_>0&&!videoAudioAnalysis_.onsets.empty()){for(double t:videoAudioAnalysis_.onsets){const float px=videoTimeline_.l+(videoTimeline_.r-videoTimeline_.l)*Clamp01(static_cast<float>(t/videoDuration_));Fill({px,videoTimeline_.t+1,px+1,videoTimeline_.t+5},th_.warn,0);}}
    if(videoDuration_>0){const float p=Clamp01(static_cast<float>(videoPreviewSeconds_/videoDuration_));const float px=videoTimeline_.l+(videoTimeline_.r-videoTimeline_.l)*p;Fill({px-2,videoTimeline_.t-5,px+2,videoTimeline_.b+5},th_.text,2);}Text(FormatTime(videoPreviewSeconds_)+L" / "+FormatTime(videoDuration_),{videoTimeline_.l,controlsY+28,videoTimeline_.r,controlsY+52},10,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING);

    FRect side{rightX,162,W-30,H-78};Fill(side,th_.panel,10);Stroke(side,th_.line,1,10);const float l=side.l+18,r=side.r-18;float sy=side.t+12;
    Text(L"SOURCE",{l,sy,r,sy+20},10,th_.muted,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);sy+=24;
    Text(L"AUDIO",{l,sy,l+60,sy+20},9,th_.muted);Text(videoAudioPath_.empty()?L"—":videoAudioPath_.filename().wstring(),{l+64,sy,r,sy+20},10,th_.text);sy+=24;
    Text(L"LYRICS",{l,sy,l+60,sy+20},9,th_.muted);Text(videoLyricsPath_.empty()?L"—":videoLyricsPath_.filename().wstring(),{l+64,sy,r,sy+20},10,th_.text);sy+=28;
    const std::wstring coverName=videoAlbumCoverPath_.empty()?L"noch nicht festgelegt":videoAlbumCoverPath_.filename().wstring();
    Text(L"VISUALS",{l,sy,l+60,sy+20},9,th_.muted);Text(std::to_wstring(videoImages_.size())+L" Bilder",{l+64,sy,l+138,sy+20},10,videoImages_.empty()?th_.warn:th_.text);Text(L"★ "+coverName,{l+142,sy,r,sy+20},9,videoAlbumCoverPath_.empty()?th_.warn:th_.cyan);sy+=28;

    videoChooseCover_={l,sy,(l+r)*0.5f-5,sy+34};videoChooseAlbumCover_={(l+r)*0.5f+5,sy,r,sy+34};Button(L"BILDER WÄHLEN",videoChooseCover_);Button(L"★ ALBUMCOVER",videoChooseAlbumCover_,!videoAlbumCoverPath_.empty());sy+=40;
    videoUseAllImagesChip_={l,sy,r,sy+30};Chip(videoUseAllImages_?L"✓ ALLE BILDER MINDESTENS 1×":L"FREIE TATARUS-BILDWAHL",videoUseAllImagesChip_,videoUseAllImages_);sy+=36;
    const float mid=(l+r)*0.5f;videoSmartCuts_={l,sy,mid-5,sy+32};videoTatarusCuts_={mid+5,sy,r,sy+32};Button(L"⚡ SMART",videoSmartCuts_,!videoAudioAnalysis_.Empty());Button(L"🧠 TATARUS",videoTatarusCuts_,!videoAudioAnalysis_.Empty());sy+=38;
    videoTatarusProduce_={l,sy,r,sy+36};Button(L"TATARUS PRODUCE",videoTatarusProduce_,!videoSongStructure_.Empty());sy+=42;

    Text(L"ANALYSE",{l,sy,r,sy+20},9,th_.muted,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);sy+=20;
    Text(videoAudioAnalysis_.Empty()?L"Audio Intelligence nicht verfügbar":L"Audio: "+std::to_wstring(videoAudioAnalysis_.onsets.size())+L" Onsets · "+std::to_wstring(videoAudioAnalysis_.pauses.size())+L" Pausen · "+std::to_wstring(videoSongStructure_.sections.size())+L" Bereiche",{l,sy,r,sy+20},9,videoAudioAnalysis_.Empty()?th_.warn:th_.ok);sy+=20;
    Text(L"Training: "+std::to_wstring(tatarusVisualBrain_.TrainingEvents())+L" Cut · "+std::to_wstring(tatarusVisualBrain_.StyleTrainingEvents())+L" Stil · "+std::to_wstring(tatarusVisualBrain_.ImageTrainingEvents())+L" Bild",{l,sy,r,sy+20},9,tatarusVisualBrain_.Trained()?th_.cyan:th_.muted);sy+=28;

    videoChooseOutput_={l,sy,r,sy+34};Button(L"VIDEO-ORDNER",videoChooseOutput_);sy+=38;
    Text(videoOutputPath_.empty()?L"Ziel: —":L"Ziel: "+videoOutputPath_.wstring(),{l,sy,r,sy+20},9,th_.muted);sy+=26;
    Text(L"PRESET",{l,sy,l+60,sy+20},9,th_.muted);Text(videoPreset_.name,{l+64,sy,r,sy+20},11,th_.cyan,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_SEMI_BOLD);sy+=26;
    Chip(L"MP4 · 1080P · 30 FPS",{l,sy,r,sy+30},true);sy+=38;

    const float settingLabelRight=l+116;const float settingControlsLeft=settingLabelRight+8;
    Text(L"SCHRIFTGRÖSSE",{l,sy,settingLabelRight,sy+30},9,th_.muted);
    videoTextSmaller_={settingControlsLeft,sy,settingControlsLeft+38,sy+30};
    videoTextSize_={settingControlsLeft+44,sy,r-44,sy+30};
    videoTextLarger_={r-38,sy,r,sy+30};
    Button(L"−",videoTextSmaller_);Chip(std::to_wstring(static_cast<int>(std::lround(videoPreset_.lyricsScale*100.0f)))+L" %",videoTextSize_,true);Button(L"+",videoTextLarger_);sy+=36;

    Text(L"TEXTFARBE",{l,sy,settingLabelRight,sy+30},9,th_.muted);
    videoTextColor_={settingControlsLeft,sy,r,sy+30};
    Fill(videoTextColor_,th_.panel2,7);Stroke(videoTextColor_,th_.line,1,7);
    const auto selectedColor=D2D1::ColorF(videoPreset_.lyricsColor.red,videoPreset_.lyricsColor.green,videoPreset_.lyricsColor.blue,1.0f);
    Fill({videoTextColor_.l+9,videoTextColor_.t+7,videoTextColor_.l+31,videoTextColor_.b-7},selectedColor,4);
    Text(VideoColorHex(videoPreset_.lyricsColor),{videoTextColor_.l+38,videoTextColor_.t,videoTextColor_.r-8,videoTextColor_.b},11,th_.text,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_FONT_WEIGHT_SEMI_BOLD);sy+=36;

    Text(L"POSITION",{l,sy,settingLabelRight,sy+30},9,th_.muted);
    videoTextHigher_={settingControlsLeft,sy,settingControlsLeft+38,sy+30};
    videoTextPosition_={settingControlsLeft+44,sy,r-44,sy+30};
    videoTextLower_={r-38,sy,r,sy+30};
    Button(L"▲",videoTextHigher_);Chip(std::to_wstring(static_cast<int>(std::lround(videoPreset_.lyricsPosition*100.0f)))+L" %",videoTextPosition_,true);Button(L"▼",videoTextLower_);sy+=38;
    if(side.b-sy>=112.0f){Text(L"Timeline: Shift=Cut · Ctrl=Transition · Alt=Motion · Rechts=Bild",{l,sy,r,sy+20},8.5f,th_.muted);sy+=24;}

    const float statusTop=std::max(sy+4,side.b-82);if(statusTop>sy+4)Stroke({l,sy,r,sy+1},th_.line,1,0);
    Text(videoExportMessage_,{l,statusTop,r,statusTop+36},9,videoExportState_==ExportState::Error?th_.danger:videoExportState_==ExportState::Done?th_.ok:th_.muted);
    Progress({l,side.b-36,r,side.b-28},static_cast<float>(videoExportProgress_),videoExportState_==ExportState::Error?th_.danger:th_.cyan);Text(std::to_wstring(static_cast<int>(videoExportProgress_*100.0))+L" %",{l,side.b-27,r,side.b-7},9,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING);
}
void App::DrawSettings(){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_;float x=204;Text(L"SETTINGS",{x,96,W-30,126},18,th_.text,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);Fill({x,160,W-30,600},th_.panel,10);Stroke({x,160,W-30,600},th_.line,1,10);Text(L"WHISPER BACKEND",{x+24,180,x+250,210},11,th_.muted,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_FONT_WEIGHT_BOLD);Text(L"Inference: faster-whisper / CTranslate2. UI und Audio sind rein native Windows-C++-Komponenten.",{x+24,218,W-60,248},12,th_.text);Text(L"Model",{x+24,280,x+130,310},11,th_.muted);Text(model_,{x+160,280,x+340,310},12,th_.cyan);Text(L"Device",{x+24,320,x+130,350},11,th_.muted);Text(device_,{x+160,320,x+340,350},12,th_.text);Text(L"Compute",{x+24,360,x+130,390},11,th_.muted);Text(compute_,{x+160,360,x+340,390},12,th_.text);Text(L"Language",{x+24,400,x+130,430},11,th_.muted);Text(language_,{x+160,400,x+340,430},12,th_.text);Text(L"Cache",{x+24,440,x+130,470},11,th_.muted);Text(fs::path(ExeDirectory()).append(L".hf\\hub").wstring(),{x+160,440,W-60,470},11,th_.muted);Text(L"Videoausgabe",{x+24,490,x+140,520},11,th_.muted);Text(videoOutputRoot_,{x+160,490,W-60,520},11,th_.text);Text(L"Cover-Suche",{x+24,530,x+140,560},11,th_.muted);Text(coverRoot_.empty()?L"Noch kein Cover-Ordner gespeichert":coverRoot_,{x+160,530,W-60,560},11,coverRoot_.empty()?th_.muted:th_.text);}
void App::DrawFooter(){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_,H=rc.bottom/dpiScale_;Text(L"KLANGGEIST 2.2.6 // native C++20 // TATARUS FAST Render Engine // Whisper large-v3",{204,H-37,W-30,H-14},9,th_.muted,DWRITE_TEXT_ALIGNMENT_TRAILING);}

std::optional<fs::path> App::PickAudioFile(){ComPtr<IFileOpenDialog>d;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(d.GetAddressOf()))))return{};COMDLG_FILTERSPEC f[]={{L"Audio / Video",L"*.mp3;*.wav;*.flac;*.m4a;*.aac;*.ogg;*.opus;*.wma;*.mp4;*.mkv;*.webm"},{L"Alle Dateien",L"*.*"}};d->SetFileTypes(2,f);if(FAILED(d->Show(hwnd_)))return{};ComPtr<IShellItem>item;d->GetResult(item.GetAddressOf());PWSTR p=nullptr;item->GetDisplayName(SIGDN_FILESYSPATH,&p);fs::path out=p;CoTaskMemFree(p);return out;}
std::optional<fs::path> App::PickCoverFile(){ComPtr<IFileOpenDialog>d;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(d.GetAddressOf()))))return{};COMDLG_FILTERSPEC f[]={{L"Cover-Bilder",L"*.png;*.jpg;*.jpeg;*.bmp;*.tif;*.tiff;*.webp"},{L"Alle Dateien",L"*.*"}};d->SetFileTypes(2,f);d->SetTitle(L"Cover für das Lyrics-Video auswählen");if(FAILED(d->Show(hwnd_)))return{};ComPtr<IShellItem>item;d->GetResult(item.GetAddressOf());PWSTR p=nullptr;item->GetDisplayName(SIGDN_FILESYSPATH,&p);fs::path out=p;CoTaskMemFree(p);return out;}
std::vector<fs::path> App::PickImageFiles(){
    std::vector<fs::path> result;ComPtr<IFileOpenDialog>d;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(d.GetAddressOf()))))return result;
    COMDLG_FILTERSPEC f[]={{L"Video-Bilder",L"*.png;*.jpg;*.jpeg;*.bmp;*.tif;*.tiff;*.webp"},{L"Alle Dateien",L"*.*"}};d->SetFileTypes(2,f);
    DWORD options{};d->GetOptions(&options);d->SetOptions(options|FOS_ALLOWMULTISELECT|FOS_FORCEFILESYSTEM);d->SetTitle(L"Bilder für die visuelle Timeline auswählen");
    if(FAILED(d->Show(hwnd_)))return result;ComPtr<IShellItemArray>items;if(FAILED(d->GetResults(items.GetAddressOf())))return result;
    DWORD count{};items->GetCount(&count);result.reserve(count);for(DWORD i=0;i<count;++i){ComPtr<IShellItem>item;if(FAILED(items->GetItemAt(i,item.GetAddressOf())))continue;PWSTR raw=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&raw))&&raw){result.emplace_back(raw);CoTaskMemFree(raw);}}
    return result;
}
std::optional<fs::path> App::PickFolder(std::wstring_view title){ComPtr<IFileOpenDialog>d;if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(d.GetAddressOf()))))return{};DWORD opt{};d->GetOptions(&opt);d->SetOptions(opt|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);d->SetTitle(std::wstring(title).c_str());if(FAILED(d->Show(hwnd_)))return{};ComPtr<IShellItem>item;d->GetResult(item.GetAddressOf());PWSTR p=nullptr;item->GetDisplayName(SIGDN_FILESYSPATH,&p);fs::path out=p;CoTaskMemFree(p);return out;}
void App::AddFile(){if(auto p=PickAudioFile()){jobs_.push_back(Job{*p,p->parent_path()});InvalidateRect(hwnd_,nullptr,FALSE);}}
void App::AddFolder(){if(auto root=PickFolder(L"Musikordner auswählen")){watchedRoot_=*root;ScanFolder(*root);InvalidateRect(hwnd_,nullptr,FALSE);}}
void App::ScanFolder(const fs::path& root){std::error_code ec;for(fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;it!=end;it.increment(ec)){if(ec){ec.clear();continue;}if(!it->is_regular_file(ec)||!IsAudioExtension(it->path()))continue;const auto candidate=it->path();const bool known=std::any_of(jobs_.begin(),jobs_.end(),[&](const Job&j){std::error_code e;return fs::equivalent(j.path,candidate,e)||j.path==candidate;});if(!known)jobs_.push_back(Job{candidate,root});}}
void App::ChooseOutput(){
    if(activeJob_>=0){MessageBoxW(hwnd_,L"Der Lyrics-Ausgabeordner kann während einer laufenden Transkription nicht geändert werden.",L"Lyrics-Ausgabe",MB_OK|MB_ICONINFORMATION);return;}
    if(auto p=PickFolder(L"Lyrics-Ausgabeordner auswählen")){
        std::wstring error;if(!EnsureWritableDirectory(*p,error)){MessageBoxW(hwnd_,error.c_str(),L"Lyrics-Ausgabe",MB_OK|MB_ICONERROR);return;}
        outputRoot_=p->lexically_normal().wstring();queueOutputRoot_.clear();latestLyricsPath_.reset();transcriptionMessage_=L"Lyrics-Ziel: "+outputRoot_;SaveSettings();RefreshLyrics(false);InvalidateRect(hwnd_,nullptr,FALSE);
    }
}
void App::StartQueue(){
    if(jobs_.empty())return;
    std::wstring err;const fs::path selectedRoot=fs::path(outputRoot_).lexically_normal();
    if(!EnsureWritableDirectory(selectedRoot,err)){MessageBoxW(hwnd_,err.c_str(),L"Lyrics-Ausgabe",MB_OK|MB_ICONERROR);return;}
    queueOutputRoot_=selectedRoot;for(auto&j:jobs_){if(j.status==JobStatus::Error)j.status=JobStatus::Queued;if(j.status==JobStatus::Queued)j.outputRoot=queueOutputRoot_;}
    transcriptionMessage_=L"Ziel dieser Queue: "+queueOutputRoot_.wstring();SaveSettings();
    if(worker_&&worker_->Running()){if(backendReady_&&activeJob_<0)DispatchNext();InvalidateRect(hwnd_,nullptr,FALSE);return;}
    backendReady_=false;activeJob_=-1;if(!worker_->Start(ExeDirectory(),model_,device_,compute_,language_,err)){MessageBoxW(hwnd_,err.c_str(),L"Whisper Backend",MB_ICONERROR);return;}AddLog(L"Backend startet: "+model_+L" / "+device_+L" / "+compute_);InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::StopQueue(){if(worker_)worker_->Stop();backendReady_=false;if(activeJob_>=0&&activeJob_<int(jobs_.size())){jobs_[activeJob_].status=JobStatus::Error;jobs_[activeJob_].message=L"Abgebrochen";}activeJob_=-1;InvalidateRect(hwnd_,nullptr,FALSE);}
void App::DispatchNext(){
    if(!backendReady_||!worker_||!worker_->Running())return;
    for(int i=0;i<int(jobs_.size());++i){
        if(jobs_[i].status!=JobStatus::Queued)continue;
        auto& job=jobs_[i];if(job.outputRoot.empty())job.outputRoot=queueOutputRoot_.empty()?fs::path(outputRoot_):queueOutputRoot_;
        activeJob_=i;job.status=JobStatus::Running;job.progress=0;transcriptionMessage_=L"Schreibe nach: "+job.outputRoot.wstring();
        json::Value::Object o;o["cmd"]="transcribe";o["path"]=WideToUtf8(job.path.wstring());o["input_root"]=WideToUtf8(job.inputRoot.wstring());o["output_root"]=WideToUtf8(job.outputRoot.wstring());o["overwrite"]=overwrite_;
        std::wstring err;if(!worker_->Send(json::Value(std::move(o)),err)){job.status=JobStatus::Error;job.message=err;transcriptionMessage_=L"Fehler: "+err;activeJob_=-1;}InvalidateRect(hwnd_,nullptr,FALSE);return;
    }
    AddLog(L"Queue abgeschlossen.");RefreshLyrics(true);
}
void App::OnWorker(WorkerEvent* raw){
    std::unique_ptr<WorkerEvent>ev(raw);auto getS=[&](const char*k){auto*v=ev->payload.Find(k);return v?Utf8ToWide(v->AsString()):L"";};
    if(ev->type=="ready"){backendReady_=true;AddLog(L"Whisper bereit.");DispatchNext();}
    else if(ev->type=="loading")AddLog(L"Lade Modell …");
    else if(ev->type=="progress"&&activeJob_>=0){if(auto*v=ev->payload.Find("progress"))jobs_[activeJob_].progress=static_cast<float>(v->AsNumber());}
    else if((ev->type=="done"||ev->type=="skipped"||ev->type=="error")&&activeJob_>=0){
        auto&j=jobs_[activeJob_];const auto reportedPath=getS("json_path");
        if(ev->type=="done"||ev->type=="skipped"){
            j.status=ev->type=="done"?JobStatus::Done:JobStatus::Skipped;j.progress=1;
            if(!reportedPath.empty()){j.lyricsJsonPath=fs::path(reportedPath).lexically_normal();latestLyricsPath_=j.lyricsJsonPath;j.message=j.lyricsJsonPath.wstring();transcriptionMessage_=(ev->type=="done"?L"Gespeichert: ":L"Vorhanden: ")+j.message;AddLog(transcriptionMessage_);}
            else transcriptionMessage_=ev->type=="done"?L"Transkription beendet, aber der Zielpfad wurde nicht gemeldet.":L"Vorhandene Transkription übersprungen.";
        }else{j.status=JobStatus::Error;j.message=getS("message");transcriptionMessage_=L"Fehler: "+j.message;AddLog(transcriptionMessage_);}
        activeJob_=-1;DispatchNext();
    }else if(ev->type=="fatal"){transcriptionMessage_=L"FATAL: "+getS("message");AddLog(transcriptionMessage_);MessageBoxW(hwnd_,getS("message").c_str(),L"Whisper",MB_ICONERROR);}
    else if(ev->type=="log")AddLog(getS("message"));InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::AddLog(std::wstring s){log_.push_back(std::move(s));if(log_.size()>100)log_.erase(log_.begin());}

void App::RefreshLyrics(bool revealNewest){
    CommitEdit();
    std::optional<fs::path> selectedPath;
    if(doc_)selectedPath=doc_->JsonPath();
    else if(songIndex_>=0&&songIndex_<int(lyricFiles_.size()))selectedPath=lyricFiles_[songIndex_];
    const bool preserveDirty=doc_&&doc_->Dirty();

    lyricFiles_=DiscoverLyricsJson(outputRoot_);
    auto findIndex=[&](const fs::path& path){for(size_t i=0;i<lyricFiles_.size();++i)if(SamePath(lyricFiles_[i],path))return static_cast<int>(i);return -1;};
    const int selectedIndex=selectedPath?findIndex(*selectedPath):-1;
    const int latestIndex=revealNewest&&latestLyricsPath_?findIndex(*latestLyricsPath_):-1;
    const int targetIndex=!preserveDirty&&latestIndex>=0?latestIndex:selectedIndex;
    songIndex_=targetIndex;

    if(targetIndex>=0&&!preserveDirty){
        auto refreshed=std::make_unique<LyricsDocument>();std::wstring error;const auto& jsonPath=lyricFiles_[targetIndex];
        if(refreshed->Load(jsonPath,jsonPath.parent_path(),error)){doc_=std::move(refreshed);segmentIndex_=-1;segmentScroll_=0;cursorSeconds_=0;audio_.Stop();ShowWindow(edit_,SW_HIDE);}
        else{doc_.reset();songIndex_=-1;transcriptionMessage_=L"Lyrics konnten nicht geladen werden: "+error;AddLog(transcriptionMessage_);}
    }else if(selectedPath&&selectedIndex<0&&!preserveDirty){doc_.reset();segmentIndex_=-1;segmentScroll_=0;audio_.Stop();ShowWindow(edit_,SW_HIDE);}

    if(revealNewest&&!lyricFiles_.empty()){
        if(latestIndex>=0)songScroll_=latestIndex;
        else{auto newest=lyricFiles_.begin();std::error_code newestEc;auto newestTime=fs::last_write_time(*newest,newestEc);
            for(auto it=std::next(lyricFiles_.begin());it!=lyricFiles_.end();++it){
                std::error_code ec;const auto time=fs::last_write_time(*it,ec);
                if(!ec&&(newestEc||time>newestTime)){newest=it;newestTime=time;newestEc.clear();}
            }
            songScroll_=static_cast<int>(std::distance(lyricFiles_.begin(),newest));
        }
    }
    if(latestIndex>=0)latestLyricsPath_.reset();
    songScroll_=std::clamp(songScroll_,0,std::max(0,int(lyricFiles_.size())-1));
    InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::SelectSong(size_t idx){if(idx>=lyricFiles_.size())return;if(doc_&&doc_->Dirty()){if(MessageBoxW(hwnd_,L"Ungespeicherte Änderungen verwerfen?",L"Lyrics Editor",MB_YESNO|MB_ICONQUESTION)!=IDYES)return;}latestLyricsPath_.reset();auto d=std::make_unique<LyricsDocument>();std::wstring err;fs::path inputRoot=lyricFiles_[idx].parent_path(); // source.file aus JSON hat Vorrang
    if(!d->Load(lyricFiles_[idx],inputRoot,err)){MessageBoxW(hwnd_,err.c_str(),L"Lyrics laden",MB_ICONERROR);return;}doc_=std::move(d);songIndex_=static_cast<int>(idx);segmentIndex_=-1;segmentScroll_=0;cursorSeconds_=0;audio_.Stop();ShowWindow(edit_,SW_HIDE);InvalidateRect(hwnd_,nullptr,FALSE);}
void App::SelectSegment(size_t idx){if(!doc_||idx>=doc_->Segments().size())return;CommitEdit();segmentIndex_=static_cast<int>(idx);const auto&s=doc_->Segments()[idx];cursorSeconds_=s.start;SetWindowTextW(edit_,s.text.c_str());ShowWindow(edit_,SW_SHOW);UpdateEditPlacement();SetFocus(edit_);InvalidateRect(hwnd_,nullptr,FALSE);}
void App::CommitEdit(){if(!doc_||segmentIndex_<0||segmentIndex_>=int(doc_->Segments().size()))return;int len=GetWindowTextLengthW(edit_);std::wstring t(static_cast<size_t>(len)+1,L'\0');GetWindowTextW(edit_,t.data(),len+1);t.resize(static_cast<size_t>(len));while(!t.empty()&&(t.back()==L'\r'||t.back()==L'\n'||t.back()==L' '))t.pop_back();auto&s=doc_->Segments()[segmentIndex_];if(t!=s.text){s.text=std::move(t);s.edited=true;}}
void App::SaveDocument(){if(!doc_)return;CommitEdit();std::wstring err;if(!doc_->Save(err))MessageBoxW(hwnd_,err.c_str(),L"Speichern",MB_ICONERROR);else AddLog(L"Lyrics gespeichert: "+doc_->RelativeName());InvalidateRect(hwnd_,nullptr,FALSE);}
void App::PlaySelected(bool before){if(!doc_||segmentIndex_<0)return;CommitEdit();std::wstring err;if(audio_.Path()!=doc_->AudioPath()){if(!audio_.Load(doc_->AudioPath(),err)){MessageBoxW(hwnd_,err.c_str(),L"Audio",MB_ICONERROR);return;}}const auto&s=doc_->Segments()[segmentIndex_];double start=before?std::max(0.0,s.start-5.0):std::max(0.0,s.start-0.65);double end=std::min(audio_.Duration(),s.end+0.65);audio_.Play(start,end,err);cursorSeconds_=start;InvalidateRect(hwnd_,nullptr,FALSE);}
void App::PlayCursor(){if(!doc_)return;std::wstring err;if(audio_.Path()!=doc_->AudioPath()&&!audio_.Load(doc_->AudioPath(),err)){MessageBoxW(hwnd_,err.c_str(),L"Audio",MB_ICONERROR);return;}audio_.Play(cursorSeconds_,std::min(audio_.Duration(),cursorSeconds_+10.0),err);}
void App::StopAudio(){audio_.Stop();}
void App::NextSuspicious(){if(!doc_)return;const auto&v=doc_->Segments();int start=segmentIndex_+1;for(int n=0;n<int(v.size());++n){int i=(start+n)%int(v.size());if(v[i].Suspicious()){SelectSegment(i);return;}}MessageBoxW(hwnd_,L"Keine automatisch markierte Prüfstelle gefunden.",L"Lyrics Editor",MB_OK|MB_ICONINFORMATION);}
fs::path App::DiscoverCover(const fs::path& audio,const fs::path& lyrics)const{
    std::vector<fs::path> dirs;auto add=[&](const fs::path&p){if(!p.empty()&&std::find(dirs.begin(),dirs.end(),p)==dirs.end())dirs.push_back(p);};add(audio.parent_path());add(lyrics.parent_path());if(!coverRoot_.empty())add(fs::path(coverRoot_));
    const std::wstring stem=audio.stem().wstring();static constexpr std::wstring_view extensions[]={L".jpg",L".jpeg",L".png",L".bmp",L".tif",L".tiff",L".webp"};std::error_code ec;
    for(const auto&dir:dirs)for(const auto ext:extensions){const fs::path candidate=dir/(stem+std::wstring(ext));if(fs::is_regular_file(candidate,ec))return candidate;ec.clear();}
    for(const auto&dir:dirs)for(const auto ext:extensions){const fs::path candidate=dir/(L"cover"+std::wstring(ext));if(fs::is_regular_file(candidate,ec))return candidate;ec.clear();}
    return{};
}
void App::OpenVideoExportForCurrentSong(){if(!doc_){MessageBoxW(hwnd_,L"Bitte zuerst im Lyrics Editor einen Song auswählen.",L"Video Export",MB_OK|MB_ICONINFORMATION);return;}CommitEdit();if(doc_->Dirty()){std::wstring error;if(!doc_->Save(error)){MessageBoxW(hwnd_,error.c_str(),L"Lyrics speichern",MB_OK|MB_ICONERROR);return;}}
    if(!LeaveProject())return;
    StopVideoPreview();projectPath_.clear(); movie_={};songCinema_={};moviePixels_.clear();movieUndo_.clear();
    videoAudioPath_=doc_->AudioPath();videoLyricsPath_=doc_->JsonPath();videoDuration_=doc_->Duration();videoAudioAnalysis_={};videoSongStructure_={};videoPreviewSeconds_=doc_->Segments().empty()?0.0:std::min(videoDuration_,doc_->Segments().front().start+0.35);videoCoverPath_=DiscoverCover(videoAudioPath_,videoLyricsPath_);videoAlbumCoverPath_=videoCoverPath_;videoImages_.clear();videoImageProfiles_.clear();if(!videoCoverPath_.empty())videoImages_.push_back(videoCoverPath_);AnalyzeVideoImages();videoVisualTimeline_=BuildEvenVisualTimeline(videoImages_,videoDuration_);AnalyzeVideoAudio();if(videoOutputRoot_.empty())videoOutputRoot_=(fs::path(outputRoot_).parent_path()/L"videos").wstring();videoOutputPath_=fs::path(videoOutputRoot_)/(videoAudioPath_.stem().wstring()+L".mp4");videoExportState_=ExportState::Idle;videoExportProgress_=0;videoExportMessage_=videoImages_.empty()?L"Bitte Bilder wählen.":L"Startbild automatisch gefunden. Bereit zum Export.";previewRenderer_.reset();previewLoadedCover_.clear();videoPreviewBitmap_.Reset();videoPreviewDirty_=true;StopAudio();page_=Page::VideoExport;ShowWindow(edit_,SW_HIDE);savedEdits_=EditState();SaveSettings();InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::ChooseVideoCover(){
    auto images=PickImageFiles();if(images.empty())return;
    videoImages_=std::move(images);
    if(videoAlbumCoverPath_.empty()||std::find(videoImages_.begin(),videoImages_.end(),videoAlbumCoverPath_)==videoImages_.end())videoAlbumCoverPath_=videoImages_.front();
    const auto coverIt=std::find(videoImages_.begin(),videoImages_.end(),videoAlbumCoverPath_);
    if(coverIt!=videoImages_.end()&&coverIt!=videoImages_.begin())std::rotate(videoImages_.begin(),coverIt,std::next(coverIt));
    videoCoverPath_=videoAlbumCoverPath_;
    coverRoot_=videoCoverPath_.parent_path().wstring();
    AnalyzeVideoImages();
    videoVisualTimeline_=videoAudioAnalysis_.Empty()?BuildEvenVisualTimeline(videoImages_,videoDuration_):BuildSmartVisualTimeline(videoImages_,videoDuration_,videoAudioAnalysis_);
    if(!videoVisualTimeline_.clips.empty())videoVisualTimeline_.clips.front().imagePath=videoAlbumCoverPath_;
    previewRenderer_.reset();previewLoadedCover_.clear();videoPreviewBitmap_.Reset();videoPreviewDirty_=true;
    videoExportMessage_=std::to_wstring(videoImages_.size())+(videoImageProfiles_.size()==videoImages_.size()?L" Bilder analysiert · Albumcover: "+videoAlbumCoverPath_.filename().wstring():L" Bilder geladen · Analyse teilweise fehlgeschlagen.");
    SaveSettings();InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::ChooseVideoAlbumCover(){
    if(videoImages_.empty()){MessageBoxW(hwnd_,L"Bitte zuerst Bilder laden.",L"Albumcover",MB_OK|MB_ICONINFORMATION);return;}
    const auto selected=PickCoverFile();if(!selected)return;
    const auto it=std::find(videoImages_.begin(),videoImages_.end(),*selected);
    if(it==videoImages_.end()){MessageBoxW(hwnd_,L"Das Albumcover muss eines der bereits geladenen Bilder sein.",L"Albumcover",MB_OK|MB_ICONWARNING);return;}
    videoAlbumCoverPath_=*selected;videoCoverPath_=*selected;
    if(it!=videoImages_.begin())std::rotate(videoImages_.begin(),it,std::next(it));
    AnalyzeVideoImages();
    if(!videoVisualTimeline_.clips.empty())videoVisualTimeline_.clips.front().imagePath=videoAlbumCoverPath_;
    previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewSeconds_=0.0;videoPreviewDirty_=true;
    videoExportMessage_=L"Albumcover festgelegt: "+videoAlbumCoverPath_.filename().wstring()+L" · wird immer als erster Clip verwendet.";
    InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::ChooseVideoOutput(){if(auto path=PickFolder(L"Video-Ausgabeordner auswählen")){const fs::path selected=path->lexically_normal();videoOutputRoot_=selected.wstring();if(!videoAudioPath_.empty())videoOutputPath_=selected/(videoAudioPath_.stem().wstring()+L".mp4");videoExportMessage_=L"Video-Ziel festgelegt: "+videoOutputPath_.wstring();SaveSettings();InvalidateRect(hwnd_,nullptr,FALSE);}}
void App::ChooseVideoTextColor(){
    static COLORREF customColors[16]{};
    const auto channel=[](float value){return static_cast<BYTE>(std::clamp(std::lround(value*255.0f),0L,255L));};
    CHOOSECOLORW picker{};picker.lStructSize=sizeof(picker);picker.hwndOwner=hwnd_;picker.rgbResult=RGB(channel(videoPreset_.lyricsColor.red),channel(videoPreset_.lyricsColor.green),channel(videoPreset_.lyricsColor.blue));picker.lpCustColors=customColors;picker.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(!ChooseColorW(&picker))return;
    videoPreset_.lyricsColor.red=static_cast<float>(GetRValue(picker.rgbResult))/255.0f;
    videoPreset_.lyricsColor.green=static_cast<float>(GetGValue(picker.rgbResult))/255.0f;
    videoPreset_.lyricsColor.blue=static_cast<float>(GetBValue(picker.rgbResult))/255.0f;
    videoPreviewDirty_=true;videoExportMessage_=L"Textfarbe geändert: "+VideoColorHex(videoPreset_.lyricsColor);SaveSettings();InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::StartVideoExport(){if(!videoExporter_||videoExporter_->Running())return;if(videoAudioPath_.empty()||videoLyricsPath_.empty()){MessageBoxW(hwnd_,L"Bitte den Videoexport aus einem geöffneten Song im Lyrics Editor starten.",L"Video Export",MB_OK|MB_ICONINFORMATION);return;}if(videoImages_.empty()){MessageBoxW(hwnd_,L"Bitte zuerst mindestens ein Bild auswählen.",L"Video Export",MB_OK|MB_ICONINFORMATION);return;}if(videoOutputRoot_.empty()){MessageBoxW(hwnd_,L"Bitte zuerst einen Video-Ausgabeordner auswählen.",L"Video Export",MB_OK|MB_ICONINFORMATION);return;}videoOutputPath_=fs::path(videoOutputRoot_).lexically_normal()/(videoAudioPath_.stem().wstring()+L".mp4");if(videoVisualTimeline_.Empty())videoVisualTimeline_=BuildEvenVisualTimeline(videoImages_,videoDuration_);StopVideoPreview();auto job=CinemaJob();job.audioPath=videoAudioPath_;job.lyricsJsonPath=videoLyricsPath_;job.coverPath=videoCoverPath_;job.visualTimeline=videoVisualTimeline_;job.outputPath=videoOutputPath_;job.preset=videoPreset_;std::wstring error;if(!videoExporter_->Start(std::move(job),error)){MessageBoxW(hwnd_,error.c_str(),L"Video Export",MB_OK|MB_ICONERROR);return;}videoExportState_=ExportState::Preparing;videoExportProgress_=0;videoExportMessage_=L"Export nach: "+videoOutputPath_.wstring();InvalidateRect(hwnd_,nullptr,FALSE);}
void App::CancelVideoExport(){if(videoExporter_&&videoExporter_->Running()){videoExportMessage_=L"Abbruch wird ausgeführt …";videoExporter_->Cancel();InvalidateRect(hwnd_,nullptr,FALSE);}}
void App::OnExport(ExportProgress*raw){std::unique_ptr<ExportProgress>event(raw);videoExportState_=event->state;videoExportProgress_=event->progress;videoExportMessage_=event->message;if(event->state==ExportState::Done)AddLog(L"Video fertig: "+event->outputPath.wstring());else if(event->state==ExportState::Error){AddLog(L"Videoexport fehlgeschlagen: "+event->message);MessageBoxW(hwnd_,event->message.c_str(),L"Video Export",MB_OK|MB_ICONERROR);}InvalidateRect(hwnd_,nullptr,FALSE);}
void App::AnalyzeVideoImages(){
    videoImageProfiles_.clear();
    if(videoImages_.empty())return;
    ImageAnalyzer analyzer;std::wstring error;
    if(!analyzer.Analyze(videoImages_,videoImageProfiles_,error)){
        videoImageProfiles_.clear();
        videoExportMessage_=L"Visual Intelligence: "+error;
        return;
    }
}
void App::AnalyzeVideoAudio(){videoAudioAnalysis_={};videoSongStructure_={};if(videoAudioPath_.empty())return;AudioAnalyzer analyzer;std::wstring error;if(!analyzer.Analyze(videoAudioPath_,videoAudioAnalysis_,error)){videoExportMessage_=L"Audio Intelligence: "+error;return;}if(videoDuration_<=0.0)videoDuration_=videoAudioAnalysis_.duration;const std::vector<LyricSegment> emptyLyrics;const auto& lyrics=doc_?doc_->Segments():emptyLyrics;videoSongStructure_=kg::AnalyzeSongStructure(videoAudioAnalysis_,lyrics,videoDuration_);videoExportMessage_=L"Audio analysiert: "+std::to_wstring(videoAudioAnalysis_.onsets.size())+L" Onsets, "+std::to_wstring(videoAudioAnalysis_.pauses.size())+L" Pausen, "+std::to_wstring(videoSongStructure_.sections.size())+L" Songbereiche.";if(videoImages_.size()>1)videoVisualTimeline_=BuildSmartVisualTimeline(videoImages_,videoDuration_,videoAudioAnalysis_);videoPreviewDirty_=true;}
void App::ApplySmartVisualTimeline(){if(videoImages_.empty())return;if(videoAudioAnalysis_.Empty())AnalyzeVideoAudio();if(videoAudioAnalysis_.Empty())return;StopVideoPreview();videoVisualTimeline_=BuildSmartVisualTimeline(videoImages_,videoDuration_,videoAudioAnalysis_);previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewDirty_=true;videoExportMessage_=L"Smart Cuts: Bildgrenzen wurden auf musikalische Onsets und Pausen ausgerichtet.";InvalidateRect(hwnd_,nullptr,FALSE);}
void App::ApplyTatarusVisualTimeline(){if(videoImages_.empty())return;if(videoAudioAnalysis_.Empty())AnalyzeVideoAudio();if(videoAudioAnalysis_.Empty())return;StopVideoPreview();if(videoImageProfiles_.size()!=videoImages_.size())AnalyzeVideoImages();if(videoImageProfiles_.size()==videoImages_.size())videoVisualTimeline_=BuildTatarusVisualTimeline(videoImageProfiles_,videoDuration_,videoAudioAnalysis_,tatarusVisualBrain_);else videoVisualTimeline_=BuildSmartVisualTimeline(videoImages_,videoDuration_,videoAudioAnalysis_);if(!videoVisualTimeline_.clips.empty()&&!videoAlbumCoverPath_.empty())videoVisualTimeline_.clips.front().imagePath=videoAlbumCoverPath_;previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewDirty_=true;videoExportMessage_=tatarusVisualBrain_.Trained()?L"TATARUS Visual Intelligence: gelernte Bildwahl-, Cut-, Transition-, Zoom-, Drift- und Lyrics-Präferenzen wurden angewendet.":L"TATARUS Visual Intelligence: Bootstrap aktiv. Rechtsklick auf Timeline = Wunschbild auswählen und lernen.";InvalidateRect(hwnd_,nullptr,FALSE);}
void App::ApplyTatarusProduction(){
    if(videoImages_.empty())return;
    if(videoAlbumCoverPath_.empty())videoAlbumCoverPath_=videoImages_.front();
    if(videoAudioAnalysis_.Empty())AnalyzeVideoAudio();if(videoAudioAnalysis_.Empty())return;
    if(videoSongStructure_.Empty()){const std::vector<LyricSegment> emptyLyrics;const auto& lyrics=doc_?doc_->Segments():emptyLyrics;videoSongStructure_=kg::AnalyzeSongStructure(videoAudioAnalysis_,lyrics,videoDuration_);}
    StopVideoPreview();if(videoImageProfiles_.size()!=videoImages_.size())AnalyzeVideoImages();
    if(videoImageProfiles_.size()==videoImages_.size()&&!videoSongStructure_.Empty()){
        ProductionPlanOptions options;options.albumCoverPath=videoAlbumCoverPath_;options.requireAllImages=videoUseAllImages_;options.reuseCooldown=4;options.reusePenalty=0.16f;
        videoVisualTimeline_=BuildTatarusProductionTimeline(videoImageProfiles_,videoDuration_,videoAudioAnalysis_,videoSongStructure_,tatarusVisualBrain_,options);
    }else if(videoImageProfiles_.size()==videoImages_.size()){
        videoVisualTimeline_=BuildTatarusVisualTimeline(videoImageProfiles_,videoDuration_,videoAudioAnalysis_,tatarusVisualBrain_);
        if(!videoVisualTimeline_.clips.empty())videoVisualTimeline_.clips.front().imagePath=videoAlbumCoverPath_;
    }else{
        videoVisualTimeline_=BuildSmartVisualTimeline(videoImages_,videoDuration_,videoAudioAnalysis_);
        if(!videoVisualTimeline_.clips.empty())videoVisualTimeline_.clips.front().imagePath=videoAlbumCoverPath_;
    }
    std::set<fs::path> usedImages;for(const auto& clip:videoVisualTimeline_.clips)usedImages.insert(clip.imagePath);
    previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewSeconds_=0.0;videoPreviewDirty_=true;
    videoExportMessage_=L"TATARUS PRODUCE: "+std::to_wstring(videoVisualTimeline_.clips.size())+L" Clips · "+std::to_wstring(usedImages.size())+L"/"+std::to_wstring(videoImages_.size())+L" Bilder verwendet"+(videoUseAllImages_?L" · Diversity-Lock aktiv.":L" · freie Bildwahl.");
    InvalidateRect(hwnd_,nullptr,FALSE);
}
bool App::PersistTatarusBrain(std::wstring_view context){std::wstring brainError;if(tatarusVisualBrain_.Save(fs::path(ExeDirectory())/L"tatarus_visual_brain.json",brainError))return true;const std::wstring message=L"TATARUS Brain speichern fehlgeschlagen ["+std::wstring(context)+L"]: "+(brainError.empty()?L"unbekannter Fehler":brainError);AddLog(message);videoExportMessage_=message;return false;}
void App::TrainTatarusBoundary(double seconds){if(videoVisualTimeline_.clips.size()<2||videoDuration_<=0.0||videoAudioAnalysis_.Empty())return;std::size_t boundary=1;double oldTime=videoVisualTimeline_.clips[0].end;double best=std::abs(oldTime-seconds);for(std::size_t i=2;i<videoVisualTimeline_.clips.size();++i){const double t=videoVisualTimeline_.clips[i-1].end;const double d=std::abs(t-seconds);if(d<best){best=d;boundary=i;oldTime=t;}}const double left=videoVisualTimeline_.clips[boundary-1].start+1.0;const double right=videoVisualTimeline_.clips[boundary].end-1.0;if(right<=left)return;const double chosen=std::clamp(seconds,left,right);const auto preferred=tatarusVisualBrain_.Sense(chosen,videoDuration_,videoAudioAnalysis_);const auto rejected=tatarusVisualBrain_.Sense(oldTime,videoDuration_,videoAudioAnalysis_);tatarusVisualBrain_.LearnPreference(preferred,rejected);videoVisualTimeline_.clips[boundary-1].end=chosen;videoVisualTimeline_.clips[boundary].start=chosen;if(!PersistTatarusBrain(L"Training"))return;previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewSeconds_=chosen;videoPreviewDirty_=true;videoExportMessage_=L"TATARUS gelernt: Schnitt "+FormatTime(oldTime)+L" → "+FormatTime(chosen)+L" · Lernsignal #"+std::to_wstring(tatarusVisualBrain_.TrainingEvents());InvalidateRect(hwnd_,nullptr,FALSE);}
void App::TrainTatarusStyle(double seconds, bool toggleTransition){
    if(videoVisualTimeline_.clips.empty()||videoDuration_<=0.0||videoAudioAnalysis_.Empty())return;
    std::size_t index=0;
    for(std::size_t i=0;i<videoVisualTimeline_.clips.size();++i){if(seconds>=videoVisualTimeline_.clips[i].start&&seconds<videoVisualTimeline_.clips[i].end){index=i;break;}}
    auto& clip=videoVisualTimeline_.clips[index];
    const double sample=clip.start+std::max(0.0,clip.end-clip.start)*0.5;
    const auto features=tatarusVisualBrain_.Sense(sample,videoDuration_,videoAudioAnalysis_);
    if(toggleTransition&&index+1<videoVisualTimeline_.clips.size()){
        clip.transition=clip.transition==VisualTransition::CrossFade?VisualTransition::Cut:VisualTransition::CrossFade;
    }else{
        const bool intense=clip.style.zoomGain<1.15f;
        clip.style.zoomGain=intense?1.40f:0.82f;
        clip.style.driftGain=intense?0.70f:1.28f;
        clip.style.lyricsScale=intense?1.15f:0.95f;
    }
    tatarusVisualBrain_.LearnStyle(features,clip.style,clip.transition);
    if(!PersistTatarusBrain(L"Training"))return;
    previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewSeconds_=seconds;videoPreviewDirty_=true;
    videoExportMessage_=toggleTransition?L"TATARUS Stil gelernt: Übergang wurde als Präferenz gespeichert.":L"TATARUS Stil gelernt: Motion/Zoom/Lyrics-Gewichtung wurde gespeichert.";
    InvalidateRect(hwnd_,nullptr,FALSE);
}

void App::StartVideoPreview(){
    if(!movie_.path.empty()){
        StopVideoPreview();
        if(movieFrame_>=movie_.Frames()) movieFrame_=0;
        moviePreview_.Start(CinemaJob(),nullptr,movieFrame_,true);
        videoPreviewPlaying_=true;
        return;
    }
    if(songCinema_.Active() && doc_ && !videoImages_.empty()){
        StopVideoPreview();
        if(videoPreviewSeconds_>=videoDuration_)videoPreviewSeconds_=0;
        videoPreviewPlaying_=true;videoPreviewDirty_=false;
        moviePreview_.Start(CinemaJob(),doc_.get(),int(videoPreviewSeconds_*30),true);
        return;
    }
    if(videoAudioPath_.empty()||videoDuration_<=0)return;if(videoPreviewSeconds_>=videoDuration_)videoPreviewSeconds_=0;std::wstring error;if(audio_.Path()!=videoAudioPath_&&!audio_.Load(videoAudioPath_,error)){MessageBoxW(hwnd_,error.c_str(),L"Video-Vorschau",MB_OK|MB_ICONERROR);return;}if(!audio_.Play(videoPreviewSeconds_,videoDuration_,error)){MessageBoxW(hwnd_,error.c_str(),L"Video-Vorschau",MB_OK|MB_ICONERROR);return;}videoPreviewStartSeconds_=videoPreviewSeconds_;videoPreviewStarted_=std::chrono::steady_clock::now();videoPreviewPlaying_=true;InvalidateRect(hwnd_,nullptr,FALSE);}
void App::StopVideoPreview(){moviePreview_.Stop();videoPreviewPlaying_=false;audio_.Stop();InvalidateRect(hwnd_,nullptr,FALSE);}
void App::TrainTatarusImage(double seconds){
    if(videoVisualTimeline_.clips.empty()||videoDuration_<=0.0||videoAudioAnalysis_.Empty())return;
    std::size_t index=videoVisualTimeline_.clips.size()-1;
    for(std::size_t i=0;i<videoVisualTimeline_.clips.size();++i){if(seconds>=videoVisualTimeline_.clips[i].start&&seconds<videoVisualTimeline_.clips[i].end){index=i;break;}}
    const auto selected=PickCoverFile();if(!selected)return;
    ImageAnalyzer analyzer;VisualImageProfile preferred;std::wstring error;
    if(!analyzer.Analyze(*selected,preferred,error)){MessageBoxW(hwnd_,error.c_str(),L"Visual Intelligence",MB_OK|MB_ICONERROR);return;}
    VisualImageProfile rejected;bool foundRejected=false;
    for(const auto& profile:videoImageProfiles_){if(profile.path==videoVisualTimeline_.clips[index].imagePath){rejected=profile;foundRejected=true;break;}}
    if(!foundRejected&&!analyzer.Analyze(videoVisualTimeline_.clips[index].imagePath,rejected,error))return;
    const auto& clip=videoVisualTimeline_.clips[index];
    const auto context=tatarusVisualBrain_.Sense(clip.start+(clip.end-clip.start)*0.5,videoDuration_,videoAudioAnalysis_);
    tatarusVisualBrain_.LearnImagePreference(context,preferred.features,rejected.features);
    videoVisualTimeline_.clips[index].imagePath=preferred.path;
    bool exists=false;for(const auto& p:videoImages_)if(p==preferred.path){exists=true;break;}
    if(!exists){videoImages_.push_back(preferred.path);videoImageProfiles_.push_back(preferred);}
    if(!PersistTatarusBrain(L"Training"))return;
    previewRenderer_.reset();videoPreviewBitmap_.Reset();videoPreviewSeconds_=seconds;videoPreviewDirty_=true;
    videoExportMessage_=L"TATARUS gelernt: "+rejected.path.filename().wstring()+L" → "+preferred.path.filename().wstring()+L" · Bildsignal #"+std::to_wstring(tatarusVisualBrain_.ImageTrainingEvents());
    InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::UpdateVideoPreview(){videoPreviewDirty_=false;if(!rt_||!doc_||videoImages_.empty()){videoPreviewBitmap_.Reset();return;}const auto width=static_cast<std::uint32_t>(std::clamp(std::lround(videoPreviewRect_.r-videoPreviewRect_.l),320L,1280L));const auto height=std::max<std::uint32_t>(180,width*9/16);std::wstring error;
    if(!previewRenderer_||previewWidth_!=width||previewHeight_!=height){auto renderer=std::make_unique<VideoRenderer>();if(!renderer->Initialize(width,height,error)){videoPreviewBitmap_.Reset();videoExportMessage_=L"Vorschau: "+error;return;}if(videoVisualTimeline_.Empty())videoVisualTimeline_=BuildEvenVisualTimeline(videoImages_,videoDuration_);if(!renderer->LoadTimeline(videoVisualTimeline_,error)){videoPreviewBitmap_.Reset();videoExportMessage_=L"Vorschau: "+error;return;}previewRenderer_=std::move(renderer);previewWidth_=width;previewHeight_=height;previewLoadedCover_=videoCoverPath_;}
    std::vector<std::byte>pixels;if(!previewRenderer_->RenderFrame(videoPreviewSeconds_,doc_->Segments(),videoPreset_,pixels,error)){videoPreviewBitmap_.Reset();videoExportMessage_=L"Vorschau: "+error;return;}videoPreviewBitmap_.Reset();const auto properties=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);const HRESULT hr=rt_->CreateBitmap(D2D1::SizeU(width,height),pixels.data(),width*4,properties,videoPreviewBitmap_.GetAddressOf());if(FAILED(hr)){videoExportMessage_=L"Vorschaubitmap konnte nicht angezeigt werden.";videoPreviewBitmap_.Reset();}}
void App::UpdateEditPlacement(){if(!edit_)return;if(page_!=Page::Editor||!doc_||segmentIndex_<0){ShowWindow(edit_,SW_HIDE);return;}RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_;float x=204,listW=250,segW=std::max(400.f,(W-x-listW-390));float left=x+listW+12+segW+12+14,top=162+96,right=W-30-14,bottom=top+180;SetWindowPos(edit_,nullptr,int(left*dpiScale_),int(top*dpiScale_),int((right-left)*dpiScale_),int((bottom-top)*dpiScale_),SWP_NOZORDER|SWP_SHOWWINDOW);}

void App::OnClick(float x,float y){
    if(navTrans_.Contains(x,y)){StopVideoPreview();page_=Page::Transcribe;ShowWindow(edit_,SW_HIDE);}
    else if(navEdit_.Contains(x,y)){StopVideoPreview();page_=Page::Editor;RefreshLyrics(true);UpdateEditPlacement();}
    else if(navVideo_.Contains(x,y)){if(movie_.path.empty()&&videoAudioPath_.empty()&&doc_)OpenVideoExportForCurrentSong();else{page_=Page::VideoExport;ShowWindow(edit_,SW_HIDE);videoPreviewDirty_=true;}}
    else if(navSettings_.Contains(x,y)){StopVideoPreview();page_=Page::Settings;ShowWindow(edit_,SW_HIDE);}
    else if(page_==Page::Transcribe){if(btnFile_.Contains(x,y))AddFile();else if(btnFolder_.Contains(x,y))AddFolder();else if(btnOutput_.Contains(x,y))ChooseOutput();else if(btnStart_.Contains(x,y))StartQueue();else if(btnStop_.Contains(x,y))StopQueue();else if(btnClear_.Contains(x,y)&&activeJob_<0)jobs_.clear();else if(modelChip_.Contains(x,y)){if(model_==L"large-v3")model_=L"turbo";else if(model_==L"turbo")model_=L"medium";else if(model_==L"medium")model_=L"small";else model_=L"large-v3";}else if(deviceChip_.Contains(x,y)){device_=device_==L"cpu"?L"cuda":L"cpu";compute_=device_==L"cpu"?L"int8":L"float16";}else if(computeChip_.Contains(x,y)){if(device_==L"cpu")compute_=compute_==L"int8"?L"float32":L"int8";else compute_=compute_==L"float16"?L"int8_float16":L"float16";}else if(languageChip_.Contains(x,y)){language_=language_==L"auto"?L"de":language_==L"de"?L"en":L"auto";}else if(watchChip_.Contains(x,y)){watchEnabled_=!watchEnabled_;}else if(overwriteChip_.Contains(x,y)){overwrite_=!overwrite_;}}
    else if(page_==Page::Editor){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_,H=rc.bottom/dpiScale_;float sx=204,listW=250,segW=std::max(400.f,(W-sx-listW-390));FRect songs{sx,162,sx+listW,H-78};FRect segs{sx+listW+12,162,sx+listW+12+segW,H-78};if(editorVideo_.Contains(x,y))OpenVideoExportForCurrentSong();else if(editorRefresh_.Contains(x,y))RefreshLyrics(true);else if(editorSave_.Contains(x,y))SaveDocument();else if(editorApply_.Contains(x,y)){CommitEdit();}else if(editorApplyNext_.Contains(x,y)){CommitEdit();if(doc_&&segmentIndex_+1<int(doc_->Segments().size()))SelectSegment(segmentIndex_+1);}else if(editorPlay_.Contains(x,y))PlaySelected(false);else if(editorBefore_.Contains(x,y))PlaySelected(true);else if(editorStop_.Contains(x,y))StopAudio();else if(editorNext_.Contains(x,y))NextSuspicious();else if(editorSuspicious_.Contains(x,y)){onlySuspicious_=!onlySuspicious_;segmentScroll_=0;}else if(timelineRect_.Contains(x,y)&&doc_&&doc_->Duration()>0){cursorSeconds_=doc_->Duration()*std::clamp((x-timelineRect_.l)/(timelineRect_.r-timelineRect_.l),0.f,1.f);PlayCursor();}else if(songs.Contains(x,y)){int visible=std::max(1,int((songs.b-songs.t-48)/38));int start=std::clamp(songScroll_,0,std::max(0,int(lyricFiles_.size())-visible));int row=int((y-(songs.t+38))/38);if(row>=0&&row<visible&&start+row<int(lyricFiles_.size()))SelectSong(start+row);}else if(segs.Contains(x,y)&&doc_){std::vector<int>indices;for(int i=0;i<int(doc_->Segments().size());++i)if(!onlySuspicious_||doc_->Segments()[i].Suspicious())indices.push_back(i);int visible=std::max(1,int((segs.b-segs.t-48)/42));int start=std::clamp(segmentScroll_,0,std::max(0,int(indices.size())-visible));int row=int((y-(segs.t+38))/42);if(row>=0&&row<visible&&start+row<int(indices.size()))SelectSegment(indices[start+row]);}}
    else if(page_==Page::VideoExport && projectButton_.Contains(x,y)) ProjectMenu();
    else if(page_==Page::VideoExport && cinemaButton_.Contains(x,y)) EditCinema();
    else if(page_==Page::VideoExport && movieLoad_.Contains(x,y)) LoadMovie();
    else if(page_==Page::VideoExport && !movie_.path.empty()){
        if(videoExport_.Contains(x,y)) ExportMovie();
        else if(videoCancel_.Contains(x,y)) CancelVideoExport();
        else if(videoTimeline_.Contains(x,y)){
            movieFrame_=movie_.Frame(movie_.Duration()*(x-videoTimeline_.l)/(videoTimeline_.r-videoTimeline_.l));
            RefreshMovie();
        }else for(int i=0;i<22;++i) if(movieButtons_[i].Contains(x,y)){MovieAction(i);break;}
    }
    else if(page_==Page::VideoExport){if(videoChooseCover_.Contains(x,y))ChooseVideoCover();else if(videoChooseAlbumCover_.Contains(x,y))ChooseVideoAlbumCover();else if(videoUseAllImagesChip_.Contains(x,y)){videoUseAllImages_=!videoUseAllImages_;videoExportMessage_=videoUseAllImages_?L"Diversity-Lock: Alle geladenen Bilder werden vor Wiederverwendung mindestens einmal genutzt.":L"Diversity-Lock aus: TATARUS darf Bilder frei nach Score wählen.";SaveSettings();}else if(videoSmartCuts_.Contains(x,y))ApplySmartVisualTimeline();else if(videoTatarusCuts_.Contains(x,y))ApplyTatarusVisualTimeline();else if(videoTatarusProduce_.Contains(x,y))ApplyTatarusProduction();else if(videoChooseOutput_.Contains(x,y))ChooseVideoOutput();else if(videoTextSmaller_.Contains(x,y)){videoPreset_.lyricsScale=std::clamp(videoPreset_.lyricsScale-0.05f,0.60f,1.70f);videoPreviewDirty_=true;SaveSettings();}else if(videoTextSize_.Contains(x,y)){videoPreset_.lyricsScale=1.0f;videoPreviewDirty_=true;SaveSettings();}else if(videoTextLarger_.Contains(x,y)){videoPreset_.lyricsScale=std::clamp(videoPreset_.lyricsScale+0.05f,0.60f,1.70f);videoPreviewDirty_=true;SaveSettings();}else if(videoTextColor_.Contains(x,y))ChooseVideoTextColor();else if(videoTextHigher_.Contains(x,y)){videoPreset_.lyricsPosition=std::clamp(videoPreset_.lyricsPosition-0.05f,0.18f,0.86f);videoPreviewDirty_=true;SaveSettings();}else if(videoTextPosition_.Contains(x,y)){videoPreset_.lyricsPosition=0.50f;videoPreviewDirty_=true;SaveSettings();}else if(videoTextLower_.Contains(x,y)){videoPreset_.lyricsPosition=std::clamp(videoPreset_.lyricsPosition+0.05f,0.18f,0.86f);videoPreviewDirty_=true;SaveSettings();}else if(videoExport_.Contains(x,y))StartVideoExport();else if(videoCancel_.Contains(x,y))CancelVideoExport();else if(videoPreviewPlay_.Contains(x,y))StartVideoPreview();else if(videoPreviewStop_.Contains(x,y))StopVideoPreview();else if(videoTimeline_.Contains(x,y)&&videoDuration_>0){StopVideoPreview();const double clicked=videoDuration_*std::clamp((x-videoTimeline_.l)/(videoTimeline_.r-videoTimeline_.l),0.f,1.f);if(GetKeyState(VK_SHIFT)&0x8000)TrainTatarusBoundary(clicked);else if(GetKeyState(VK_CONTROL)&0x8000)TrainTatarusStyle(clicked,true);else if(GetKeyState(VK_MENU)&0x8000)TrainTatarusStyle(clicked,false);else{videoPreviewSeconds_=clicked;videoPreviewDirty_=true;}}}
    InvalidateRect(hwnd_,nullptr,FALSE);
}
void App::OnWheel(short d,float x,float y){int step=d>0?-3:3;if(page_==Page::Transcribe)queueScroll_=std::max(0,queueScroll_+step);else if(page_==Page::Editor){RECT rc;GetClientRect(hwnd_,&rc);float W=rc.right/dpiScale_,H=rc.bottom/dpiScale_;float sx=204,listW=250,segW=std::max(400.f,(W-sx-listW-390));if(FRect{sx,162,sx+listW,H-78}.Contains(x,y))songScroll_=std::max(0,songScroll_+step);else if(FRect{sx+listW+12,162,sx+listW+12+segW,H-78}.Contains(x,y))segmentScroll_=std::max(0,segmentScroll_+step);}InvalidateRect(hwnd_,nullptr,FALSE);}
void App::OnKey(WPARAM key){
    if(page_==Page::VideoExport&&(GetKeyState(VK_CONTROL)&0x8000)){
        if(key=='S'){SaveProject(hwnd_,(GetKeyState(VK_SHIFT)&0x8000)!=0);return;}
        if(key=='O'){OpenProject();return;}
    }
    if(page_==Page::VideoExport && !movie_.path.empty()){
        if(key==VK_SPACE) MovieAction(0);
        if(key==VK_LEFT) MovieAction(2);
        if(key==VK_RIGHT) MovieAction(3);
        if(key=='I') MovieAction(4);
        if(key=='O') MovieAction(5);
        if(key=='Z' && (GetKeyState(VK_CONTROL)&0x8000)) MovieAction(8);
        InvalidateRect(hwnd_,nullptr,FALSE);
        return;
    }
    if(page_==Page::Editor){if(GetFocus()==edit_&&(GetKeyState(VK_CONTROL)&0x8000)&&key==VK_RETURN){CommitEdit();if(doc_&&segmentIndex_+1<int(doc_->Segments().size()))SelectSegment(segmentIndex_+1);return;}if(key==VK_F5)RefreshLyrics(true);if(key==VK_SPACE&&GetFocus()!=edit_)PlaySelected(false);}else if(page_==Page::VideoExport&&key==VK_SPACE){if(videoPreviewPlaying_)StopVideoPreview();else StartVideoPreview();}}

void App::LoadSettings(){outputRoot_=(fs::path(ExeDirectory())/L"lyrics").wstring();const auto p=fs::path(ExeDirectory())/L"klanggeist_studio.json";if(fs::exists(p)){try{auto j=json::Parse(ReadUtf8File(p));if(auto*v=j.Find("output_root"))outputRoot_=Utf8ToWide(v->AsString());if(auto*v=j.Find("model"))model_=Utf8ToWide(v->AsString());if(auto*v=j.Find("device"))device_=Utf8ToWide(v->AsString());if(auto*v=j.Find("compute"))compute_=Utf8ToWide(v->AsString());if(auto*v=j.Find("language"))language_=Utf8ToWide(v->AsString());if(auto*v=j.Find("watch"))watchEnabled_=v->AsBool(true);if(auto*v=j.Find("overwrite"))overwrite_=v->AsBool(false);if(auto*v=j.Find("watched_root");v&&v->IsString()&&!v->AsString().empty())watchedRoot_=fs::path(Utf8ToWide(v->AsString()));if(auto*v=j.Find("cover_root");v&&v->IsString())coverRoot_=Utf8ToWide(v->AsString());if(auto*v=j.Find("video_output_root");v&&v->IsString())videoOutputRoot_=Utf8ToWide(v->AsString());if(auto*v=j.Find("video_use_all_images"))videoUseAllImages_=v->AsBool(true);if(auto*v=j.Find("video_lyrics_scale"))videoPreset_.lyricsScale=std::clamp(static_cast<float>(v->AsNumber(1.0)),0.60f,1.70f);if(auto*v=j.Find("video_lyrics_position"))videoPreset_.lyricsPosition=std::clamp(static_cast<float>(v->AsNumber(0.50)),0.18f,0.86f);if(auto*v=j.Find("video_lyrics_color_r"))videoPreset_.lyricsColor.red=std::clamp(static_cast<float>(v->AsNumber(0.24)),0.0f,1.0f);if(auto*v=j.Find("video_lyrics_color_g"))videoPreset_.lyricsColor.green=std::clamp(static_cast<float>(v->AsNumber(0.88)),0.0f,1.0f);if(auto*v=j.Find("video_lyrics_color_b"))videoPreset_.lyricsColor.blue=std::clamp(static_cast<float>(v->AsNumber(1.0)),0.0f,1.0f);}catch(...){}}if(videoOutputRoot_.empty())videoOutputRoot_=(fs::path(outputRoot_).parent_path()/L"videos").wstring();RefreshLyrics();}
void App::SaveSettings(){json::Value::Object o;o["output_root"]=WideToUtf8(outputRoot_);o["model"]=WideToUtf8(model_);o["device"]=WideToUtf8(device_);o["compute"]=WideToUtf8(compute_);o["language"]=WideToUtf8(language_);o["watch"]=watchEnabled_;o["overwrite"]=overwrite_;o["watched_root"]=watchedRoot_?WideToUtf8(watchedRoot_->wstring()):std::string{};o["cover_root"]=WideToUtf8(coverRoot_);o["video_output_root"]=WideToUtf8(videoOutputRoot_);o["video_use_all_images"]=videoUseAllImages_;o["video_lyrics_scale"]=static_cast<double>(videoPreset_.lyricsScale);o["video_lyrics_position"]=static_cast<double>(videoPreset_.lyricsPosition);o["video_lyrics_color_r"]=static_cast<double>(videoPreset_.lyricsColor.red);o["video_lyrics_color_g"]=static_cast<double>(videoPreset_.lyricsColor.green);o["video_lyrics_color_b"]=static_cast<double>(videoPreset_.lyricsColor.blue);o["video_preset"]="Klanggeist Lyrics Video";o["video_container"]="mp4";try{AtomicWriteUtf8(fs::path(ExeDirectory())/L"klanggeist_studio.json",json::Dump(json::Value(std::move(o)),2)+"\n");}catch(...){} }

} // namespace

int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int){App app(h);return app.Run();}
