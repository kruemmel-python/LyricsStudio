#pragma once
#include "cinema_dialog.hpp"
namespace kg {
struct DialogSmoke {
    static bool Run(VideoExportJob job,const LyricsDocument* doc){
        INITCOMMONCONTROLSEX init{sizeof(init),ICC_BAR_CLASSES};
        InitCommonControlsEx(&init);
        CinemaDialog d;
        d.job=std::move(job);d.doc=doc;d.duration=3;d.count=90;d.frame=24;
        bool saved=false;
        d.OnSave([&](HWND,const Cinema& c,int at){
            saved=c.Slots(KrEmblem)==2&&at==60&&c.Slot(KrEmblem,1).style==EmblemStyle::Runes;
            return saved;
        });
        auto h=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(2200),nullptr,
                                  CinemaDialog::Proc,reinterpret_cast<LPARAM>(&d));
        if(!h)return false;
        if(GetWindowTextLengthW(GetDlgItem(h,280))==0||SendDlgItemMessageW(h,201,CB_GETCOUNT,0,0)!=10)return false;
        auto command=[h](int id,int code=BN_CLICKED){
            SendMessageW(h,WM_COMMAND,MAKEWPARAM(id,code),LPARAM(GetDlgItem(h,id)));
        };
        auto select=[&](int i){
            SendDlgItemMessageW(h,210,LB_SETCURSEL,i,0);
            command(210,LBN_SELCHANGE);
        };
        if(SendDlgItemMessageW(h,210,LB_GETCOUNT,0,0)!=FxCount)return false;
        command(208);if(d.index!=Track1)return false;
        command(207);if(d.index!=Eq)return false;
        select(CryingChild);
        if(!(GetWindowLongW(GetDlgItem(h,308),GWL_STYLE)&WS_VISIBLE)||
           (GetWindowLongW(GetDlgItem(h,307),GWL_STYLE)&WS_VISIBLE))return false;
        CheckDlgButton(h,308,BST_CHECKED);command(308);
        if(!d.Current().loop)return false;
        command(206);if(d.index!=Fire)return false;
        select(KrEmblem);
        if(SendDlgItemMessageW(h,312,CB_GETCOUNT,0,0)!=7)return false;
        SendDlgItemMessageW(h,312,CB_SETCURSEL,3,0);command(312,CBN_SELCHANGE);
        if(!d.Current().enabled||d.Current().style!=EmblemStyle::Ravens)return false;
        select(Raven);
        if(d.Current().style!=EmblemStyle::Coin)return false;
        select(KrEmblem);
        if(SendDlgItemMessageW(h,312,CB_GETCURSEL,0,0)!=3)return false;
        d.frame=60;command(315);
        if(d.job.cinema.Slots(KrEmblem)!=2||d.Current().start!=2)return false;
        SendDlgItemMessageW(h,312,CB_SETCURSEL,6,0);command(312,CBN_SELCHANGE);
        command(315);
        if(d.job.cinema.Slots(KrEmblem)!=2)return false;
        command(321);if(!saved)return false;
        SendDlgItemMessageW(h,314,CB_SETCURSEL,0,0);command(314,CBN_SELCHANGE);
        if(d.frame!=24||d.Current().style!=EmblemStyle::Ravens)return false;
        command(316);
        if(d.Current().style!=EmblemStyle::Runes||d.job.cinema.Slots(KrEmblem)!=1)return false;
        d.frame=24;
        command(205);if(d.index!=Grade)return false;
        command(204);command(202);
        select(Glitter);command(210,LBN_DBLCLK);
        SetDlgItemTextW(h,281,L"2,900");
        command(281,EN_KILLFOCUS);
        if(d.Current().end!=2.9)return false;
        command(291);
        if(!d.job.cinema.layers[Glitter].keys.contains(24) || !d.job.cinema.layers[Fog].enabled)return false;
        select(Fire);command(210,LBN_DBLCLK);
        SendDlgItemMessageW(h,240,TBM_SETPOS,TRUE,9);
        SendMessageW(h,WM_HSCROLL,0,LPARAM(GetDlgItem(h,240)));
        command(238);
        if(!d.job.cinema.layers[Fire].enabled||!d.job.cinema.cues[Drop]||d.job.cinema.gainDb!=9)return false;
        select(Raven);d.frame=0;command(315);
        d.frame=63;command(315);
        SendDlgItemMessageW(h,312,CB_SETCURSEL,6,0);command(312,CBN_SELCHANGE);
        d.frame=82;d.Start(false);
        auto deadline=GetTickCount64()+15000;
        while(d.pixels.empty()&&GetTickCount64()<deadline){d.Poll();Sleep(10);}
        RECT r{};GetClientRect(h,&r);
        BITMAPINFO b{};b.bmiHeader={sizeof(BITMAPINFOHEADER),r.right,-r.bottom,1,32,BI_RGB,0,0,0,0,0};
        auto dc=CreateCompatibleDC(nullptr);
        void* data{};
        auto bitmap=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&data,nullptr,0);
        auto old=SelectObject(dc,bitmap);
        POINT origin{},offset{};
        ClientToScreen(h,&origin);
        RECT outer{};GetWindowRect(h,&outer);
        SendMessageW(h,WM_ERASEBKGND,WPARAM(dc),0);
        SetViewportOrgEx(dc,outer.left-origin.x,outer.top-origin.y,&offset);
        SendMessageW(h,WM_PRINT,WPARAM(dc),PRF_CLIENT|PRF_CHILDREN);
        GdiFlush();
        BITMAPFILEHEADER f{19778,DWORD(54+r.right*r.bottom*4),0,0,54};
        std::ofstream out(doc?"studio-song.bmp":"studio-movie.bmp",std::ios::binary);
        out.write(reinterpret_cast<char*>(&f),sizeof(f));
        out.write(reinterpret_cast<char*>(&b.bmiHeader),sizeof(BITMAPINFOHEADER));
        out.write(static_cast<char*>(data),r.right*r.bottom*4);
        SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
        DestroyWindow(h);
        return !d.pixels.empty();
    }
};
}
