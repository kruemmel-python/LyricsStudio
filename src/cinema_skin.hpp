#pragma once
#include "studio_theme.hpp"
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#pragma comment(lib,"uxtheme.lib")
#pragma comment(lib,"dwmapi.lib")

namespace kg {
// Keep the keyboard, mouse, accessibility and focus behavior of the Win32
// controls. Only replace their paint pass with the main editor's palette.
class CinemaSkin {
public:
    std::vector<std::pair<float,bool>> starts;
private:
    Theme theme;
    HWND dialog{};
    HFONT normal{},bold{},brand{},logo{};
    static COLORREF Color(D2D1_COLOR_F v){
        return RGB(int(v.r*255+.5f),int(v.g*255+.5f),int(v.b*255+.5f));
    }
    const COLORREF bg=Color(theme.bg),panel=Color(theme.panel),surface=Color(theme.panel2),
        line=Color(theme.line),text=Color(theme.text),muted=Color(theme.muted),cyan=Color(theme.cyan);
    HBRUSH bgBrush=CreateSolidBrush(bg),panelBrush=CreateSolidBrush(panel),surfaceBrush=CreateSolidBrush(surface);
    int Px(int units)const{return MulDiv(units,int(GetDpiForWindow(dialog)),96);}
    RECT Rect(int l,int t,int r,int b)const{
        RECT box{l,t,r,b};MapDialogRect(dialog,&box);return box;
    }
    static void Round(HDC dc,RECT r,COLORREF fill,COLORREF border,int radius){
        auto oldPen=SelectObject(dc,GetStockObject(DC_PEN));
        auto oldBrush=SelectObject(dc,GetStockObject(DC_BRUSH));
        SetDCPenColor(dc,border);SetDCBrushColor(dc,fill);
        RoundRect(dc,r.left,r.top,r.right,r.bottom,radius*2,radius*2);
        SelectObject(dc,oldPen);SelectObject(dc,oldBrush);
    }
    void Label(HDC dc,RECT r,const wchar_t* s,COLORREF color,HFONT font,UINT align=DT_CENTER)const{
        auto prev=SelectObject(dc,font);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
        DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
        SelectObject(dc,prev);
    }
    HFONT Font(int size,int weight)const{
        return CreateFontW(-Px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    }
    void Control(HWND win,HDC dc)const{
        RECT r{};GetClientRect(win,&r);
        const int id=GetDlgCtrlID(win);
        int save=SaveDC(dc);
        FillRect(dc,&r,panelBrush);
        const bool enabled=IsWindowEnabled(win)!=FALSE;
        const bool focus=GetFocus()==win;
        const int half=r.bottom/2;
        wchar_t value[256]{};GetWindowTextW(win,value,256);
        if((id>=280&&id<=283)||(id>=304&&id<=306)){
            Round(dc,r,surface,focus?cyan:line,Px(5));
            Label(dc,r,value,text,normal);
        }else if(id==212||id==240||(id>=260&&id<=263)){
            RECT thumb{};
            SendMessageW(win,TBM_GETTHUMBRECT,0,LPARAM(&thumb));
            int x=(thumb.left+thumb.right)/2;
            int edge=std::max(3L,(thumb.right-thumb.left)/2);
            int rad=Px(5);
            Round(dc,{edge,half-Px(2),r.right-edge,half+Px(2)},line,line,Px(2));
            if(enabled&&x>edge)Round(dc,{edge,half-Px(2),x,half+Px(2)},cyan,cyan,Px(2));
            if(id==212)for(auto [fraction,selected]:starts){
                const int mark=edge+int(std::round(fraction*(r.right-2*edge)));
                Round(dc,{mark-1,1,mark+2,half-2},selected?text:cyan,selected?text:cyan,2);
            }
            Round(dc,{x-rad,half-rad,x+rad,half+rad},enabled?cyan:muted,focus?text:panel,rad);
        }else if(id==201||id==290||id==312||id==314){
            auto sel=SendMessageW(win,CB_GETCURSEL,0,0);
            if(sel!=CB_ERR)SendMessageW(win,CB_GETLBTEXT,sel,LPARAM(value));
            Round(dc,r,surface,focus?cyan:line,Px(6));
            r.left+=Px(9);r.right-=Px(22);
            Label(dc,r,sel==CB_ERR?L"Keine Marken":value,sel==CB_ERR?muted:text,normal,DT_LEFT);
            Label(dc,{r.right,0,r.right+Px(21),r.bottom},L"▾",cyan,bold);
        }else{
            const bool check=(GetWindowLongPtrW(win,GWL_STYLE)&BS_TYPEMASK)==BS_AUTOCHECKBOX;
            const auto state=SendMessageW(win,BM_GETSTATE,0,0);
            bool active=check?(state&BST_CHECKED)!=0:(id==IDOK||id==202||id==213||id==291||id==307||id==section);
            const bool pressed=(state&BST_PUSHED)!=0;
            const bool danger=id==204||id==292||id==316;
            COLORREF accent=danger?Color(theme.danger):cyan;
            COLORREF ink=!enabled?muted:(danger||active?accent:text);
            if(check){
                const int size=Px(7);
                Round(dc,{1,half-size,1+2*size,half+size},active?cyan:surface,focus?text:active?cyan:muted,Px(4));
                if(active)Label(dc,{0,0,2*size+2,r.bottom},L"✓",panel,bold);
                r.left=2*size+Px(6);Label(dc,r,value,ink,normal,DT_LEFT);
            }else{
                Round(dc,r,pressed?line:danger?RGB(71,18,26):active?RGB(13,56,69):surface,
                      focus?text:(active||danger?accent:line),Px(7));
                if(id==253&&enabled){
                    Round(dc,{Px(7),half-Px(5),Px(17),half+Px(5)},swatch,line,Px(5));r.left+=Px(11);
                }
                Label(dc,r,value,ink,bold);
            }
        }
        RestoreDC(dc,save);
    }
    static LRESULT CALLBACK Paint(HWND win,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR data){
        auto& skin=*reinterpret_cast<CinemaSkin*>(data);
        const int id=GetDlgCtrlID(win);
        const bool edit=(id>=280&&id<=283)||(id>=304&&id<=306);
        if(edit&&GetFocus()==win)return DefSubclassProc(win,msg,wp,lp);
        if(msg==WM_ERASEBKGND)return 1;
        if(msg==WM_PAINT||msg==WM_PRINTCLIENT){
            PAINTSTRUCT ps{};
            auto dc=msg==WM_PAINT?BeginPaint(win,&ps):reinterpret_cast<HDC>(wp);
            if(dc)skin.Control(win,dc);
            if(msg==WM_PAINT)EndPaint(win,&ps);
            return 0;
        }
        const auto result=DefSubclassProc(win,msg,wp,lp);
        if(msg==BM_SETCHECK||msg==BM_SETSTATE||msg==WM_SETTEXT||msg==WM_ENABLE||
           msg==WM_KILLFOCUS||msg==WM_SETFOCUS||msg==CB_SETCURSEL||msg==TBM_SETPOS||
           msg==WM_LBUTTONUP||(msg==WM_MOUSEMOVE&&(wp&MK_LBUTTON)))InvalidateRect(win,nullptr,FALSE);
        return result;
    }
public:
    int section{205};
    COLORREF swatch{};
    void Init(HWND hwnd){
        dialog=hwnd;
        BOOL dark=TRUE;DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));
        normal=Font(12,FW_NORMAL);bold=Font(12,FW_SEMIBOLD);brand=Font(18,FW_BOLD);logo=Font(25,FW_BOLD);
        for(HWND win=GetWindow(hwnd,GW_CHILD);win;win=GetWindow(win,GW_HWNDNEXT)){
            int id=GetDlgCtrlID(win);
            wchar_t name[64]{};GetClassNameW(win,name,64);
            std::wstring_view type(name);
            const bool combo=type==L"ComboBox";
            if(type==L"Button"||type==TRACKBAR_CLASSW||combo)
                SetWindowSubclass(win,Paint,1,reinterpret_cast<DWORD_PTR>(this));
            if(type==L"Edit"){
                SetWindowSubclass(win,Paint,1,reinterpret_cast<DWORD_PTR>(this));
                SendMessageW(win,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(Px(5),Px(3)));
                SetWindowTheme(win,L"DarkMode_Explorer",nullptr);
            }
            if(combo||id==210)SetWindowTheme(win,L"DarkMode_Explorer",nullptr);
            if(type==L"Static"&&id!=211)SendMessageW(win,WM_SETFONT,WPARAM(id==250||id==216||id==241?bold:normal),FALSE);
            if(id==210)SendMessageW(win,LB_SETITEMHEIGHT,0,Px(24));
        }
    }
    void Backdrop(HDC dc)const{
        int save=SaveDC(dc);
        RECT client{};GetClientRect(dialog,&client);FillRect(dc,&client,bgBrush);
        for(auto box:{Rect(5,3,611,31),Rect(5,35,157,362),Rect(161,35,385,214),
                      Rect(161,218,385,310),Rect(161,314,385,362),Rect(389,35,611,362),Rect(5,366,611,391)})
            Round(dc,box,panel,line,Px(10));
        Label(dc,Rect(9,4,43,29),L"KG",cyan,logo);
        Label(dc,Rect(46,4,157,19),L"KLANGGEIST",text,brand,DT_LEFT);
        Label(dc,Rect(46,18,157,29),L"CINEMA STUDIO",muted,normal,DT_LEFT);
        RestoreDC(dc,save);
    }
    INT_PTR Colors(HWND win,HDC dc,UINT msg)const{
        const int id=GetDlgCtrlID(win);
        const bool label=msg==WM_CTLCOLORSTATIC;
        SetBkColor(dc,label?panel:surface);
        SetTextColor(dc,id==250||id==216||id==241||(id>=270&&id<=273)?cyan:
            label&&id!=320&&id!=322&&id!=323?muted:text);
        return reinterpret_cast<INT_PTR>(label?panelBrush:surfaceBrush);
    }
    INT_PTR Background()const{return reinterpret_cast<INT_PTR>(bgBrush);}
    void Row(const DRAWITEMSTRUCT& d)const{
        if(d.itemID==UINT(-1))return;
        const auto dc=d.hDC;auto box=d.rcItem;int save=SaveDC(dc);
        FillRect(dc,&box,panelBrush);
        wchar_t s[128]{};SendMessageW(d.hwndItem,LB_GETTEXT,d.itemID,LPARAM(s));
        const bool selected=(d.itemState&ODS_SELECTED)!=0;
        const bool active=s[0]==L'●';
        if(selected)Round(dc,box,RGB(15,51,61),cyan,Px(6));
        auto dot=box;dot.right=dot.left+Px(23);box.left=dot.right;
        Label(dc,dot,active?L"●":L"○",active?cyan:muted,normal);
        Label(dc,box,s+3,selected?cyan:text,selected?bold:normal,DT_LEFT);
        RestoreDC(dc,save);
    }
    ~CinemaSkin(){
        for(auto f:{normal,bold,brand,logo})if(f)DeleteObject(f);
        for(auto b:{bgBrush,panelBrush,surfaceBrush})DeleteObject(b);
    }
};
}
