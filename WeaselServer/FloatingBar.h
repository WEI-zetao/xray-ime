#pragma once
#include <BlockAppearance.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include "resource.h"
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"shlwapi.lib")

class FloatingBar {
  RimeWithWeaselHandler& engine;
  HWND server,win=nullptr;
  ULONG_PTR token=0;
  IStream* stream=nullptr;
  Gdiplus::Bitmap* atlas=nullptr;
  int width=270,height=36;
  bool night=false,en=false,ascii=false,drag=false;
  POINT grab{};
  void refresh(){
    HWND front=GetForegroundWindow();
    MONITORINFO mi={sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(front,MONITOR_DEFAULTTOPRIMARY),&mi);
    RECT r{};
    bool full=front&&front!=GetShellWindow()&&GetWindowRect(front,&r)&&
      r.left<=mi.rcMonitor.left&&r.top<=mi.rcMonitor.top&&
      r.right>=mi.rcMonitor.right&&r.bottom>=mi.rcMonitor.bottom;
    if(!block_ui::preference(L"ShowBar",1)||(full&&block_ui::preference(L"HideFull",1))||!front){
      if(IsWindowVisible(win))ShowWindow(win,SW_HIDE);
      return;
    }
    bool n=block_ui::dark(),e=engine.BarOption("ascii_mode"),p=engine.BarOption("ascii_punct");
    if(n!=night||e!=en||p!=ascii){
      night=n;en=e;ascii=p;InvalidateRect(win,nullptr,FALSE);
    }
    if(!IsWindowVisible(win))ShowWindow(win,SW_SHOWNOACTIVATE);
  }
  void paint(){
    using namespace Gdiplus;
    PAINTSTRUCT ps;
    HDC dc=BeginPaint(win,&ps);
    {
      Bitmap buffer(width,height);
      Graphics g(&buffer);
      g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
      g.DrawImage(atlas,Rect(0,0,width,height),152,night?335:100,1289,night?175:170,UnitPixel);
      auto label=[&](int center,const wchar_t* text,DWORD bg,DWORD fg){
        int x=center*width/1289;
        SolidBrush fill{Color(bg)},ink{Color(fg)};
        g.FillRectangle(&fill,x-height/4,height/4,height/2,height/2);
        Font font(L"Segoe UI",height*.46f,FontStyleBold,UnitPixel);
        StringFormat fmt;
        fmt.SetAlignment(StringAlignmentCenter);
        fmt.SetLineAlignment(StringAlignmentCenter);
        g.DrawString(text,-1,&font,PointF(float(x),height*.49f),&fmt,&ink);
      };
      if(en)label(346,L"A",night?0xffc39aff:0xffd3e998,0xff291b23);
      if(ascii)label(523,L",.",night?0xff231a32:0xffffebcf,night?0xffdfc5ff:0xff562910);
      g.Flush(FlushIntentionSync);
      Graphics screen(dc);
      screen.DrawImage(&buffer,0,0,width,height);
    }
    EndPaint(win,&ps);
  }
  void menu(){
    HMENU m=CreatePopupMenu();
    DWORD selected=block_ui::preference(L"Indicator");
    AppendMenuW(m,selected?0:MF_CHECKED,1,L"A  \u6781\u7b80\u4e0b\u5212\u7ebf");
    AppendMenuW(m,selected?MF_CHECKED:0,2,L"B  \u5f69\u8272\u952e\u5e3d");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,0,3,L"\u8f93\u5165\u6cd5\u8bbe\u7f6e");
    AppendMenuW(m,0,4,L"\u8bcd\u5e93\u7ba1\u7406");
    POINT pt;GetCursorPos(&pt);
    int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,win,nullptr);
    DestroyMenu(m);
    if(id==1||id==2)block_ui::save(L"Indicator",id-1);
    if(id==3||id==4)PostMessageW(server,WM_COMMAND,id==3?ID_WEASELTRAY_SETTINGS:ID_WEASELTRAY_DICT_MANAGEMENT,0);
  }
  void click(int x){
    if(x<240)return;
    if(x<435)engine.BarOption("ascii_mode",true);
    else if(x<600)engine.BarOption("ascii_punct",true);
    else if(x<760)ShellExecuteW(nullptr,L"open",L"ms-settings:sound",nullptr,nullptr,SW_SHOW);
    else if(x<920)ShellExecuteW(nullptr,L"open",L"osk.exe",nullptr,nullptr,SW_SHOW);
    else if(x<1080){
      block_ui::save(L"Theme",(block_ui::preference(L"Theme")+1)%3);
    }else PostMessageW(server,WM_COMMAND,ID_WEASELTRAY_SETTINGS,0); // Full settings center
    refresh();
  }
  static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto b=reinterpret_cast<FloatingBar*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(!b)return DefWindowProcW(h,msg,w,l);
    int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
    switch(msg){
      case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
      case WM_PAINT:b->paint();return 0;
      case WM_TIMER:b->refresh();return 0;
      case WM_RBUTTONUP:b->menu();return 0;
      case WM_LBUTTONDOWN:
        if(x*1289/b->width<240){b->drag=true;b->grab={x,y};SetCapture(h);}
        return 0;
      case WM_MOUSEMOVE:
        if(b->drag){
          POINT pt;GetCursorPos(&pt);
          MONITORINFO mi={sizeof(mi)};
          GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
          auto a=mi.rcWork;
          SetWindowPos(h,nullptr,(std::clamp)(pt.x-b->grab.x,a.left,a.right-b->width),
            (std::clamp)(pt.y-b->grab.y,a.top,a.bottom-b->height),0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        }
        return 0;
      case WM_CAPTURECHANGED:b->drag=false;return 0;
      case WM_LBUTTONUP:
        if(b->drag)ReleaseCapture();
        else b->click(x*1289/b->width);
        return 0;
    }
    return DefWindowProcW(h,msg,w,l);
  }
 public:
  FloatingBar(RimeWithWeaselHandler& handler,HWND owner):engine(handler),server(owner){
    auto mod=GetModuleHandleW(nullptr);
    auto res=FindResourceW(mod,MAKEINTRESOURCEW(31416),RT_RCDATA);
    Gdiplus::GdiplusStartupInput input;
    if(!res||Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok)return;
    stream=SHCreateMemStream((BYTE*)LockResource(LoadResource(mod,res)),SizeofResource(mod,res));
    if(!stream)return;
    atlas=Gdiplus::Bitmap::FromStream(stream);
    if(!atlas||atlas->GetLastStatus()!=Gdiplus::Ok)return;
    WNDCLASSW wc={};wc.lpfnWndProc=proc;wc.hInstance=mod;
    wc.lpszClassName=L"BlockPinyinBar";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc))return;
    RECT a{};SystemParametersInfoW(SPI_GETWORKAREA,0,&a,0);
    HDC dc=GetDC(nullptr);int dpi=GetDeviceCaps(dc,LOGPIXELSX);ReleaseDC(nullptr,dc);
    width=MulDiv(width,dpi,96);height=MulDiv(height,dpi,96);
    win=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,
      L"Block Pinyin",WS_POPUP,a.right-width-16,a.bottom-height-12,width,height,nullptr,nullptr,mod,nullptr);
    if(!win)return;
    SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)this);
    SetWindowRgn(win,CreateRoundRectRgn(0,0,width+1,height+1,height/2,height/2),FALSE);
    SetTimer(win,1,300,nullptr);refresh();
  }
  ~FloatingBar(){
    if(win)DestroyWindow(win);
    delete atlas;
    if(stream)stream->Release();
    if(token)Gdiplus::GdiplusShutdown(token);
  }
};
