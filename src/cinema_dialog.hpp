#pragma once
#include "movie_preview.hpp"
#include "cinema_skin.hpp"
#include <commctrl.h>
#include <commdlg.h>
#include <functional>
#pragma comment(lib,"comctl32.lib")

namespace kg {
class CinemaDialog {
    friend struct DialogSmoke;
    HWND h{};
    VideoExportJob job;
    const LyricsDocument* doc{};
    MoviePreview preview;
    std::vector<BYTE> pixels;
    int index{},frame{},count{};
    bool updating{},playing{};
    double duration{};
    CinemaSkin skin;
    std::array<size_t,FxCount> selected{};
    std::function<bool(HWND,const Cinema&,int)> saveProject;
    Layer& Current(){return job.cinema.Slot(index,selected[index]);}
    void Placements(){
        skin.starts.clear();
        InvalidateRect(Item(212),nullptr,FALSE);
        if(!Cinema::IsEmblem(index))return;
        auto& c=job.cinema;
        SendDlgItemMessageW(h,314,CB_RESETCONTENT,0,0);
        std::multimap<double,size_t> sorted;
        for(size_t n=0;n<c.Slots(index);++n)sorted.emplace(c.Slot(index,n).start,n);
        int row=0;
        for(auto [time,n]:sorted){
            auto& e=c.Slot(index,n);
            auto text=FormatTime(time,true)+L"   "+emblemNames[int(e.style)]+(e.enabled?L"":L" (aus)");
            SendDlgItemMessageW(h,314,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
            SendDlgItemMessageW(h,314,CB_SETITEMDATA,row,LPARAM(n));
            if(n==selected[index])SendDlgItemMessageW(h,314,CB_SETCURSEL,row,0);
            if(e.enabled)skin.starts.emplace_back(Clamp01(float(time/duration)),n==selected[index]);
            ++row;
        }
        EnableWindow(Item(316),c.Slots(index)>1||Current().enabled);
        Set(317,L"Zum Kopieren die gewünschte Zeit ansteuern und + Hier einsetzen wählen.");
    }
    void JumpToPlacement(){
        preview.Stop();playing=false;Set(213,L"Play");
        frame=std::clamp(int(std::lround(Current().start*30)),0,count-1);
        Cursor();Rebuild();Load();Schedule();
    }
    HWND Item(int id)const{return GetDlgItem(h,id);}
    void Set(int id,const std::wstring& s){SetDlgItemTextW(h,id,s.c_str());}
    void Check(int id,bool on){CheckDlgButton(h,id,on?BST_CHECKED:BST_UNCHECKED);}
    bool On(int id)const{return IsDlgButtonChecked(h,id)==BST_CHECKED;}
    int Value(int id){return int(SendDlgItemMessageW(h,id,TBM_GETPOS,0,0));}
    void Range(int id,int a,int b,int x){
        SendDlgItemMessageW(h,id,TBM_SETRANGEMIN,FALSE,a);
        SendDlgItemMessageW(h,id,TBM_SETRANGEMAX,TRUE,b);
        SendDlgItemMessageW(h,id,TBM_SETPOS,TRUE,x);
    }
    void Number(int id,double v){
        wchar_t text[64]{};
        swprintf_s(text,L"%.3f",v);Set(id,text);
    }
    double Read(int id,double lo,double hi){
        wchar_t buf[64]{};
        GetDlgItemTextW(h,id,buf,64);
        for(auto& ch:buf)if(ch==L',')ch=L'.';
        double val=wcstod(buf,nullptr);
        return std::isfinite(val)?std::clamp(val,lo,hi):lo;
    }
    void Schedule(){
        if(updating)return;
        SetTimer(h,2,290,nullptr);
    }
    void Cursor(){
        Set(216,FormatTime(frame/30.,true)+L" / "+FormatTime(duration,true));
        SendDlgItemMessageW(h,212,TBM_SETPOS,TRUE,frame);
    }
    void Start(bool play){
        KillTimer(h,2);
        if(play&&frame>=count-1)frame=0;
        playing=play;Set(213,play?L"Pause":L"Play");
        Cursor();
        Set(320,L"FAST FFmpeg · Vorschau wird geladen …");
        preview.Start(job,doc,frame,play);
    }
    void Poll(){
        std::vector<BYTE> data;
        bool done{};int f{};std::wstring err;
        if(!preview.Poll(data,f,done,err))return;
        if(!data.empty()){
            pixels.swap(data);frame=f;Cursor();
            InvalidateRect(Item(211),nullptr,FALSE);
            Set(320,Cinema::IsEmblem(index)?L"Die Markierungen zeigen die Einsätze. Die Auswahl springt zur Startzeit.":
                L"Setzen speichert die Intensität am Abspielkopf. Zwischen zwei Marken wird weich überblendet.");
        }
        if(done){
            playing=false;Set(213,L"Play");
            if(!err.empty())Set(320,err);
        }
    }
    void Draw(const DRAWITEMSTRUCT& info){
        const auto& r=info.rcItem;
        FillRect(info.hDC,&r,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        if(pixels.empty())return;
        BITMAPINFO bmp{};
        bmp.bmiHeader={sizeof(BITMAPINFOHEADER),768,-432,1,32,BI_RGB,0,0,0,0,0};
        const int w=std::min<int>(r.right,r.bottom*16/9),height=w*9/16;
        SetStretchBltMode(info.hDC,HALFTONE);
        SetBrushOrgEx(info.hDC,0,0,nullptr);
        StretchDIBits(info.hDC,(r.right-w)/2,(r.bottom-height)/2,w,height,0,0,768,432,pixels.data(),&bmp,DIB_RGB_COLORS,SRCCOPY);
    }
    void Rebuild(){
        HWND list=Item(210);
        const auto scroll=SendMessageW(list,LB_GETTOPINDEX,0,0);
        SendMessageW(list,WM_SETREDRAW,FALSE,0);
        SendMessageW(list,LB_RESETCONTENT,0,0);
        for(int i=0;i<int(FxCount);++i){
            auto& e=job.cinema.layers[i];
            auto text=std::wstring(job.cinema.Enabled(i)?L"●  ":L"○  ")+fxNames[i]+(e.keys.empty()?L"":L"  ◆");
            SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
        }
        SendMessageW(list,LB_SETTOPINDEX,scroll,0);
        SendMessageW(list,LB_SETCURSEL,index,0);
        SendMessageW(list,WM_SETREDRAW,TRUE,0);
        InvalidateRect(list,nullptr,TRUE);
    }
    void Keys(){
        SendDlgItemMessageW(h,290,CB_RESETCONTENT,0,0);
        int selectedKey=0,k=0;
        for(auto [at,v]:Current().keys){
            auto text=FormatTime(at/30.,true)+L" · "+std::to_wstring(int(std::round(v*100)))+L"%";
            SendDlgItemMessageW(h,290,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
            if(at<=frame)selectedKey=k;
            ++k;
        }
        SendDlgItemMessageW(h,290,CB_SETCURSEL,selectedKey,0);
    }
    void Values(){
        auto& e=Current();
        e.strength=Value(260)/100.f;e.opacity=Value(261)/100.f;
        e.speed=Value(262)/100.f;e.scale=Value(263)/100.f;
        for(int i=0;i<4;i++) Set(270+i,std::to_wstring(Value(260+i))+L" %");
        job.cinema.gainDb=Value(240);
        Set(241,(job.cinema.gainDb>0?L"+":std::wstring{})+std::to_wstring(job.cinema.gainDb)+L" dB");
    }
    void Load(){
        updating=true;
        auto& e=Current();auto& c=job.cinema;
        skin.section=index>=Track1?208:index>=Eq?207:index>=Fire?206:205;
        skin.swatch=e.color;
        for(int i:{205,206,207,208,253})InvalidateRect(Item(i),nullptr,FALSE);
        Set(250,fxNames[index]);Check(251,e.enabled);Check(252,e.reactive);
        Check(242,c.mute);Range(240,-60,9,c.gainDb);
        for(int i=0;i<int(CueCount);++i)Check(230+i,c.cues[i]);
        Range(260,0,100,int(std::round(e.strength*100)));
        Range(261,0,100,int(std::round(e.opacity*100)));
        Range(262,25,300,int(std::round(e.speed*100)));
        Range(263,25,300,int(std::round(e.scale*100)));
        Values();
        Number(280,e.start);Number(281,e.end);Number(282,e.fadeIn);Number(283,e.fadeOut);
        Keys();
        const bool eq=index==Eq,focus=index==Focus,track=index>=Track1;
        for(int i=301;i<=306;++i)ShowWindow(Item(i),eq||(focus&&i!=303&&i!=306)?SW_SHOW:SW_HIDE);
        const bool effect=index>=CryingChild&&index<Track1;
        ShowWindow(Item(307),track?SW_SHOW:SW_HIDE);
        ShowWindow(Item(308),track||effect?SW_SHOW:SW_HIDE);
        ShowWindow(Item(309),track?SW_SHOW:SW_HIDE);
        if(track||effect)Check(308,e.loop);
        if(eq){
            Set(301,L"Tiefen (dB)");Set(302,L"Mitten (dB)");Set(303,L"Höhen (dB)");
            Number(304,c.eqLow);Number(305,c.eqMid);Number(306,c.eqHigh);
        }else if(focus){
            Set(301,L"Fokus X %");Set(302,L"Fokus Y %");Number(304,c.focusX*100);Number(305,c.focusY*100);
        }else if(track){
            Set(309,e.file.empty()?L"Keine Datei":e.file.filename().wstring());
        }
        const bool colored=index==Grade||index==Golden||index==Night||index==Bloom||index==Flare||
            (index>=Fire&&index<=Glitter)||index==Mono||index==Neon||index==Leaves;
        EnableWindow(Item(253),colored);
        const bool tempo=(index>=Fire&&index<=Glitter)||track||index==Grain||index==Flare||index==Ramp||
            index==Shake||index==Zoom||index==Glitch||index==Leaves||index==Raven||index==KrEmblem||index==Thunder;
        EnableWindow(Item(262),tempo);
        EnableWindow(Item(263),index<Eq&&index!=Grade&&index!=Night&&index!=Mirror&&
            index!=Ramp&&index!=Mono&&index!=Vivid&&index!=Stabilize&&index!=Neon);
        EnableWindow(Item(252),index!=Ramp);
        std::wstring hint=L"Start und Ende gelten für den ausgewählten Effekt. 0 am Ende folgt der Filmlänge.";
        if(index==Ramp)hint=L"Zeitlupe mit Aufholphase. Bild und Ton ändern zusammen ihr Tempo, die Filmlänge bleibt gleich.";
        bool emblem=index==Raven||index==KrEmblem;
        for(int id=311;id<=317;++id)ShowWindow(Item(id),emblem?SW_SHOW:SW_HIDE);
        ShowWindow(Item(310),emblem?SW_HIDE:SW_SHOW);
        Placements();
        if(emblem){
            SendDlgItemMessageW(h,312,CB_SETCURSEL,int(e.style),0);
            hint=L"Auftritt 3 s, Stillstand 3 s, Ausklang 2 s. Tempo ändert nur Auftritt und Ausklang. Bei 100 % bitte 8 s einplanen.";
        }
        if(index==Scope)hint=L"Schwarze Balken über allen Ebenen. 100 % ergibt 2,39:1. Die Regler ändern die Balkenhöhe, die Balken bleiben deckend.";
        if(index==Focus)hint=L"Fokuszentrum in Prozent. Größe regelt die scharfe Zone. Keine automatische Motivfreistellung.";
        if(index==Eq)hint=L"Drei Bänder von −12 bis +12 dB. Intensität bestimmt die Stärke der Korrektur.";
        if(index==Fade)hint=L"Bild und Ton gemeinsam ein- und ausblenden. Größe 100 % entspricht einer Sekunde.";
        if(index==Whoosh)hint=L"Ein Rauschen am Startpunkt und an Schnittmarken. Die Drop-Erkennung liefert zusätzliche Impulse.";
        if(index==Crackle)hint=L"Knisterndes Holzfeuer. Die Schleife überblendet sich automatisch.";
        if(index==Thunder)hint=L"Donnerschlag mit nachrollendem Grollen. Das Tempo regelt den Abstand. Bei aktivem Blitz folgt der Donner dem Blitz.";
        if(index==Lightning)hint=L"Enthält Lichtblitze. Der Effekt Donner folgt automatisch dem Blitztempo.";
        if(effect)hint=L"Spielt einmal ab der Startmarke. Mit Wiederholen läuft der Klang bis zur Endmarke oder zum Filmende.";
        if(track)hint=L"Start bestimmt den Einsatz. Intensität regelt den Pegel unabhängig vom Originalton.";
        if(index==Stabilize)hint=L"Gleicht kleine Verschiebungen aus. Für den Rand wird das Bild etwas vergrößert.";
        if(index==Normalize)hint=L"Gleicht Pegelunterschiede während der Wiedergabe automatisch aus.";
        Set(310,hint);
        updating=false;
    }
    void StoreTimes(){
        if(updating)return;
        auto& e=Current();
        double start=Read(280,0,duration),end=Read(281,0,duration);
        if(std::abs(start-e.start)>.0005){
            if(Cinema::IsEmblem(index)){
                e.MoveEmblem(start,duration);
                end=e.end;Number(281,end);
            }else e.start=start;
        }
        if(std::abs(end-e.end)>.0005)e.end=end;
        e.fadeIn=Read(282,0,duration);e.fadeOut=Read(283,0,duration);
        if(index==Eq){
            job.cinema.eqLow=float(Read(304,-12,12));job.cinema.eqMid=float(Read(305,-12,12));
            job.cinema.eqHigh=float(Read(306,-12,12));
        }
        if(index==Focus){job.cinema.focusX=float(Read(304,0,100)/100);job.cinema.focusY=float(Read(305,0,100)/100);}
    }
    void Change(int id,int code){
        if(updating)return;
        auto& c=job.cinema;auto& layer=Current();
        if(id==IDCANCEL){EndDialog(h,IDCANCEL);return;}
        if(id==IDOK||id==321){
            StoreTimes();
            if(id==321){preview.Stop();playing=false;Set(213,L"Play");}
            for(size_t n=0;n<FxCount;++n)for(size_t slot=0;slot<c.Slots(n);++slot){
                auto& l=c.Slot(n,slot);
                if(l.enabled&&(l.start>=duration||(l.end>0&&l.end<=l.start)||(n>=Track1&&!fs::is_regular_file(l.file)))){
                    index=int(n);selected[n]=slot;Rebuild();Load();
                    MessageBoxW(h,L"Bitte Zeitbereich oder Tondatei des gewählten Effekts prüfen.",L"Cinema Studio",MB_ICONWARNING);
                    return;
                }
            }
            if(id==321){
                if(saveProject&&saveProject(h,c,frame))Set(320,L"Projekt gespeichert – einschließlich der aktuellen Cinema-Einstellungen.");
                return;
            }
            EndDialog(h,IDOK);return;
        }
        if(id>=205&&id<=208){
            constexpr int jump[]={Grade,Fire,Eq,Track1};
            index=jump[id-205];
            SendDlgItemMessageW(h,210,LB_SETCURSEL,index,0);
            SendDlgItemMessageW(h,210,LB_SETTOPINDEX,index,0);
            Load();return;
        }
        if(id==210 && code==LBN_SELCHANGE){
            index=int(SendDlgItemMessageW(h,210,LB_GETCURSEL,0,0));
            if(index<0)index=0;
            Load();return;
        }
        if((id>=280&&id<=283)||(id>=304&&id<=306)){
            if(code==EN_KILLFOCUS){StoreTimes();Placements();Schedule();}
            return;
        }
        if(id==213){
            if(playing){preview.Stop();playing=false;Set(213,L"Play");}
            else Start(true);
            return;
        }
        if(id==214||id==215){frame=std::clamp(frame+(id==214?-1:1),0,count-1);Start(false);return;}
        if(Cinema::IsEmblem(index)){
            auto& slot=selected[index];
            if(id==314&&code==CBN_SELCHANGE){
                auto row=SendDlgItemMessageW(h,314,CB_GETCURSEL,0,0);
                if(row==CB_ERR)return;
                slot=size_t(SendDlgItemMessageW(h,314,CB_GETITEMDATA,row,0));
                JumpToPlacement();return;
            }
            if(id==315){
                for(size_t n=0;n<c.Slots(index);++n){
                    auto& other=c.Slot(index,n);
                    if(std::lround(other.start*30)==frame){
                        slot=n;other.enabled=true;JumpToPlacement();
                        Set(320,L"Einsatz an dieser Position ausgewählt. Für einen weiteren Einsatz die Zeit ändern.");
                        return;
                    }
                }
                slot=c.AddEmblem(index,slot,frame/30.,duration);
                JumpToPlacement();return;
            }
            if(id==316){
                c.RemoveEmblem(index,slot);
                slot=std::min(slot,c.Slots(index)-1);
                JumpToPlacement();return;
            }
        }
        if(id==312&&code==CBN_SELCHANGE&&(index==Raven||index==KrEmblem)){
            int choice=int(SendDlgItemMessageW(h,312,CB_GETCURSEL,0,0));
            if(choice<0||choice>=int(std::size(emblemNames)))return;
            if(!layer.enabled&&c.Slots(index)==1&&layer.start==0&&layer.end==0&&layer.keys.empty())layer.MoveEmblem(frame/30.,duration);
            layer.style=EmblemStyle(choice);layer.enabled=true;
        }else if(id==202||id==203){if(id==202)selected={};c.Preset(int(SendDlgItemMessageW(h,201,CB_GETCURSEL,0,0)),id==203);}
        else if(id==204){
            auto sections=c.sections;auto cuts=c.cuts;
            selected={};c={};c.sections=std::move(sections);c.cuts=std::move(cuts);
        }else if(id==251||(id==210&&code==LBN_DBLCLK))layer.enabled=!layer.enabled;
        else if(id==252)layer.reactive=On(252);
        else if(id==242)c.mute=On(242);
        else if(id>=230&&id<=237)c.cues[id-230]=On(id);
        else if(id==238||id==239)c.cues.fill(id==238);
        else if(id==253){
            static COLORREF custom[16]{};
            CHOOSECOLORW pick{sizeof(pick)};pick.hwndOwner=h;pick.rgbResult=layer.color;
            pick.lpCustColors=custom;pick.Flags=CC_FULLOPEN|CC_RGBINIT;
            if(ChooseColorW(&pick))layer.color=pick.rgbResult;
        }else if(id==284){
            if(Cinema::IsEmblem(index))layer.MoveEmblem(frame/30.,duration);
            else layer.start=frame/30.;
        }
        else if(id==285)layer.end=(frame+1)/30.;
        else if(id==286)layer.start=layer.end=0;
        else if(id==291){layer.keys[frame]=layer.strength;layer.enabled=true;}
        else if((id==290&&code==CBN_SELCHANGE)||id==292){
            int k=int(SendDlgItemMessageW(h,290,CB_GETCURSEL,0,0));
            if(k<0||k>=int(layer.keys.size()))return;
            auto at=std::next(layer.keys.begin(),k);
            if(id==292)layer.keys.erase(at);
            else {frame=std::clamp(at->first,0,count-1);layer.strength=at->second;Cursor();}
        }else if(id==307){
            wchar_t path[32768]{};
            OPENFILENAMEW of{sizeof(of)};of.hwndOwner=h;of.lpstrFile=path;of.nMaxFile=32768;
            of.lpstrFilter=L"Tondatei\0*.wav;*.mp3;*.ogg;*.aac;*.m4a;*.flac;*.opus;*.mp4;*.webm\0Alle Dateien\0*.*\0";
            of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
            if(GetOpenFileNameW(&of)){layer.file=path;layer.enabled=true;}
        }else if(id==308)layer.loop=On(308);
        else return;
        Rebuild();Load();Schedule();
    }
    static INT_PTR CALLBACK Proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
        auto* self=reinterpret_cast<CinemaDialog*>(GetWindowLongPtrW(hwnd,DWLP_USER));
        if(msg==WM_INITDIALOG){
            self=reinterpret_cast<CinemaDialog*>(lp);self->h=hwnd;
            SetWindowLongPtrW(hwnd,DWLP_USER,lp);
            self->skin.Init(hwnd);
            EnableWindow(self->Item(321),bool(self->saveProject));
            for(auto name:emblemNames)SendDlgItemMessageW(hwnd,312,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
            for(auto name:cinemaNames)SendDlgItemMessageW(hwnd,201,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
            SendDlgItemMessageW(hwnd,201,CB_SETCURSEL,0,0);
            self->Range(212,0,self->count-1,self->frame);
            self->Rebuild();self->Load();SetTimer(hwnd,1,30,nullptr);self->Start(false);return TRUE;
        }
        if(!self)return FALSE;
        switch(msg){
        case WM_TIMER:if(wp==1)self->Poll();else self->Start(self->playing);return TRUE;
        case WM_ERASEBKGND:self->skin.Backdrop(reinterpret_cast<HDC>(wp));return TRUE;
        case WM_MEASUREITEM:if(wp==210){reinterpret_cast<MEASUREITEMSTRUCT*>(lp)->itemHeight=24;return TRUE;}break;
        case WM_DRAWITEM:if(wp==210){self->skin.Row(*reinterpret_cast<DRAWITEMSTRUCT*>(lp));return TRUE;}
            if(wp==211){self->Draw(*reinterpret_cast<DRAWITEMSTRUCT*>(lp));return TRUE;}break;
        case WM_HSCROLL:
            if(!self->updating){
                if(GetDlgCtrlID(reinterpret_cast<HWND>(lp))==212){
                    self->frame=self->Value(212);self->Cursor();self->preview.Stop();self->playing=false;self->Set(213,L"Play");
                }else self->Values();
                self->Schedule();
            }
            return TRUE;
        case WM_COMMAND:self->Change(LOWORD(wp),HIWORD(wp));return TRUE;
        case WM_CLOSE:EndDialog(hwnd,IDCANCEL);return TRUE;
        case WM_CTLCOLORDLG:return self->skin.Background();
        case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:
            return self->skin.Colors(reinterpret_cast<HWND>(lp),reinterpret_cast<HDC>(wp),msg);
        }
        return FALSE;
    }
public:
    void OnSave(std::function<bool(HWND,const Cinema&,int)> fn){saveProject=std::move(fn);}
    ~CinemaDialog(){preview.Stop();}
    bool Edit(HWND owner,VideoExportJob source,const LyricsDocument* lyrics,int at,Cinema& output){
        job=std::move(source);doc=lyrics;
        duration=doc?doc->Duration():job.movie.Duration();
        count=std::max(1,int(std::ceil(duration*30-.000001)));
        frame=std::clamp(at,0,count-1);
        INITCOMMONCONTROLSEX init{sizeof(init),ICC_BAR_CLASSES};
        InitCommonControlsEx(&init);
        auto result=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(2200),owner,Proc,reinterpret_cast<LPARAM>(this));
        if(result==-1)MessageBoxW(owner,L"Cinema Studio konnte nicht geöffnet werden.",L"Klanggeist",MB_ICONERROR);
        if(result!=IDOK)return false;
        output=std::move(job.cinema);return true;
    }
};
}
