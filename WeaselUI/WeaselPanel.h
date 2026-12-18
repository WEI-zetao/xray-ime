#pragma once
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <WeaselUI.h>
#include <cmath>
#include <algorithm>
#include "PinyinDisplay.h"
#include <BlockAppearance.h>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"shlwapi.lib")
#pragma comment(lib,"msimg32.lib")
#undef min
#undef max

namespace weasel {
namespace px = Gdiplus;
class WeaselPanel {
  friend struct PreviewTest;
  UI& ui;
  HWND win{}, owner{};
  WNDPROC old{};
  ULONG_PTR token{};
  IStream* stream{};
  std::unique_ptr<px::Bitmap> atlas;
  std::vector<DWORD> pixels;
  struct Layer {
    HDC dc{}; HBITMAP bmp{}; HGDIOBJ prev{}; void* bits{};
    int w{},h{};
    void clear(){
      if(dc){ SelectObject(dc,prev); DeleteObject(bmp); DeleteDC(dc); dc=nullptr; }
    }
    ~Layer(){clear();}
    void size(int x,int y){
      if(dc && x==w && y==h)return;
      clear(); w=x;h=y;
      BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),x,-y,1,32,BI_RGB};
      dc=CreateCompatibleDC(nullptr);
      bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
      prev=SelectObject(dc,bmp);
    }
  } base,frame,burst;
  HWND fx{};
  ULONGLONG strike=0;
  POINT origin{};
  bool night=false;
  void blast(){
    float t=float(GetTickCount64()-strike)/360.f;
    if(!fx||t>=1){
      KillTimer(win,3);if(fx)::ShowWindow(fx,SW_HIDE);return;
    }
    int side=d(156),mid=side/2;
    burst.size(side,side);if(!burst.bits)return;
    px::Bitmap bm(side,side,side*4,PixelFormat32bppPARGB,(BYTE*)burst.bits);
    px::Graphics g(&bm);g.Clear(px::Color(0u));
    float q=1-powf(1-t,3);
    DWORD opacity=DWORD(250*(1-t)*(1-t))<<24;
    for(int i=0;i<56;i++){
      float a=2.39996f*i;
      float radius=d(7)+q*d(24+(i*23)%43);
      int x=mid+int(cos(a)*radius),y=mid+int(sin(a)*radius*.73)+int(t*t*d(25));
      DWORD rgb=night?(i%2?0xb976ff:0x65efff):(i%2?0x88cb38:0xffac19);
      px::SolidBrush brush(px::Color(opacity|(i%5?rgb:0xffffff)));
      int n=std::max(1,int((1-t)*d(2+i%4)));
      g.FillRectangle(&brush,x,y,n,n);
      if(i%6==0){
        g.FillRectangle(&brush,x-n,y,n*3,n);g.FillRectangle(&brush,x,y-n,n,n*3);
      } else if(t<.45f) {
        for(int j=1;j<=3;j++)g.FillRectangle(&brush,x-int(cos(a)*j*n),y-int(sin(a)*j*n*.73),n,n);
      }
    }
    g.Flush(px::FlushIntentionSync);
    POINT at{origin.x-mid,origin.y-mid},zero{};
    SIZE sz{side,side};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(fx,nullptr,&at,&sz,burst.dc,&zero,0,&blend,ULW_ALPHA);
    ::ShowWindow(fx,SW_SHOWNOACTIVATE);
  }
  RECT caret{},work{};
  POINT pos{};
  std::vector<px::Rect> cells;
  bool dark=false,preview=false,above=false,counting=false,ready=false;
  int dpi=96,sel=0,phase=0;
  ULONGLONG start=0,settingsAt=0;
  bool split=true,enableImpact=true,enableBurst=true;
  int wordSize=17,inputSize=15,duration=310;
  void loadSettings(){
    auto now=GetTickCount64();
    if(settingsAt&&now-settingsAt<750)return;
    settingsAt=now;
    dark=readTheme();
    split=block_ui::preference(L"Split",1)!=0;
    enableImpact=block_ui::preference(L"Impact",1)!=0;
    enableBurst=block_ui::preference(L"Burst",1)!=0;
    wordSize=15+2*(std::min)(3UL,block_ui::preference(L"WordSize",1));
    inputSize=13+2*(std::min)(3UL,block_ui::preference(L"InputSize",1));
    const int times[]={180,310,450};
    duration=times[(std::min)(2UL,block_ui::preference(L"Duration",1))];
  }
  bool animating=false;
  int glideFrom=0,glideNow=0;
  int d(int n)const{return MulDiv(n,dpi,96);}
  bool readTheme(){return block_ui::dark();}
  void monitor(){
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromRect(&caret,MONITOR_DEFAULTTONEAREST),&mi);
    work=mi.rcWork;
  }
  void place(){
    above=caret.bottom+d(6)+base.h>work.bottom;
    pos.x=std::max<int>(work.left,std::min<int>(work.right-base.w,caret.left-d(18)));
    pos.y=std::max<int>(work.top,above?caret.top-base.h-d(4):caret.bottom+d(4));
  }
  void upload(Layer& l){
    if(!l.bits)return;
    SIZE size{l.w,l.h}; POINT zero{};
    BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(win,nullptr,&pos,&size,l.dc,&zero,0,&blend,ULW_ALPHA);
  }
  void paint(){
    loadSettings();
    const auto& ctx=ui.ctx(); const auto& ci=ctx.cinfo;
    auto title=ctx.aux.str.empty()?ctx.preedit.str:ctx.aux.str;
    size_t cursor=title.size();
    if(ctx.aux.str.empty())title=pinyin_display::format(title,cursor,split);
    if(title.empty() && ci.candies.empty()){ready=false;return;}
    monitor();
    px::Bitmap measure(1,1); px::Graphics mg(&measure);
    px::Font word(L"Microsoft YaHei UI",float(d(wordSize)),0,px::UnitPixel);
    px::Font digitFont(L"Segoe UI",float(d(12)),1,px::UnitPixel);
    px::Font input(L"Microsoft YaHei UI",float(d(inputSize)),0,px::UnitPixel);
    px::StringFormat fmt(px::StringFormat::GenericTypographic());
    fmt.SetFormatFlags(px::StringFormatFlagsNoWrap);
    fmt.SetLineAlignment(px::StringAlignmentCenter);
    fmt.SetTrimming(px::StringTrimmingEllipsisCharacter);
    auto width=[&](const std::wstring& s,px::Font& f){
      px::RectF box;mg.MeasureString(s.c_str(),-1,&f,px::PointF(0,0),&fmt,&box);
      return int(ceil(box.Width))+d(2);
    };
    const int cap=std::max(d(180),int(work.right-work.left)-d(12));
    int x=d(16),y=d(55),right=0;
    cells.clear();
    for(auto& c:ci.candies){
      int cw=std::min(cap-d(32),width(c.str,word)+d(38));
      if(x+cw+d(16)>cap){x=d(16);y+=d(36);}
      cells.emplace_back(x,y,cw,d(35));x+=cw+d(1);right=std::max(right,x);
    }
    int tw=width(title,input);
    int w=std::min(cap,std::max({right+d(15),tw+d(235),d(372)}));
    int h=y+d(48);
    base.size(w,h); if(!base.bits)return;
    px::Bitmap surface(w,h,w*4,PixelFormat32bppPARGB,(BYTE*)base.bits);
    px::Graphics g(&surface); g.Clear(px::Color(0u));
    g.SetInterpolationMode(px::InterpolationModeBilinear);
    g.SetTextRenderingHint(px::TextRenderingHintAntiAliasGridFit);
    auto slice=[&](int a,int b,int sw,int sh,int X,int Y,int W,int H){
      if(W<=0||H<=0||X<0||Y<0||X+W>w||Y+H>h)return;
      auto mix=[](DWORD a,DWORD b,unsigned t){
        constexpr DWORD m=0xff00ff;
        DWORD rb=(((a&m)*(256-t)+(b&m)*t)>>8)&m;
        DWORD ag=(((a>>8&m)*(256-t)+(b>>8&m)*t))&0xff00ff00;
        return rb|ag;
      };
      int step=(sw<<16)/W;
      for(int j=0;j<H;j++){
        int v=std::max(0,((j*2+1)*sh*128/H)-128);
        auto row=pixels.data()+a+(b+(v>>8))*1774;
        auto out=(DWORD*)base.bits+(Y+j)*w+X;
        int u=step/2-32768;
        for(int i=0;i<W;i++,u+=step){
          int k=u>>16;unsigned t=(u>>8)&255;
          DWORD p=mix(mix(row[k],row[k+1],t),mix(row[k+1774],row[k+1775],t),v&255);
          if(sh!=143||p>=0xff000000)*out=p;
          else if(p>>24)*out=p+mix(*out,0,p>>24);
          out++;
        }
      }
    };
    // Anchor both illustrated ends. Stretch only the blank central texture.
    int xs[]={63,257,dark?954:1060,1712};
    int xd[]={0,d(50),w-d(dark?188:164),w};
    int ys[]={dark?396:0,dark?552:214,dark?644:294,dark?712:373};
    int yd[]={dark?d(14):0,d(55),h-d(16),h};
    for(int j=0;j<3;j++)for(int i=0;i<3;i++)
      slice(xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j],xd[i],yd[j],xd[i+1]-xd[i],yd[j+1]-yd[j]);
    auto draw=[&](const std::wstring& s,px::Font& f,int X,int Y,int W,int H,DWORD col){
      px::SolidBrush ink{px::Color(col)};
      g.DrawString(s.c_str(),-1,&f,px::RectF(float(X),float(Y),float(W),float(H)),&fmt,&ink);
    };
    DWORD fg=dark?0xfffaf6ff:0xff332319;
    draw(title,input,d(51),d(20),w-d(170),d(30),fg);
    int cx=cursor==title.size()?tw:(cursor?width(title.substr(0,cursor),input):0);
    if(ctx.aux.str.empty()&&!title.empty()&&cx<w-d(174)){
      px::SolidBrush caretInk(px::Color(dark?0xff82f8ff:0xff587933));
      g.FillRectangle(&caretInk,d(53)+cx,d(27),d(2),d(16));
    }
    sel=ci.highlighted;
    for(int i=0;i<(int)cells.size();i++){
      auto r=cells[i]; bool on=i==sel;
      if(on){
        int a=dark?918:410, b=dark?1362:858,p=d(14);
        slice(a,736,58,143,r.X,r.Y,p,r.Height);
        slice(a+58,736,b-a-116,143,r.X+p,r.Y,r.Width-2*p,r.Height);
        slice(b-58,736,58,143,r.GetRight()-p,r.Y,p,r.Height);
      }
      draw(std::to_wstring(i+1),digitFont,r.X+d(10),r.Y,r.Width,d(33),on?(dark?0xff49246d:0xff39562d):(dark?0xffbcb6de:0xff886548));
      draw(ci.candies[i].str,word,r.X+d(24),r.Y-d(1),r.Width-d(30),d(34),on?(dark?0xff24123d:0xff173d28):fg);
    }
    g.Flush(px::FlushIntentionSync);
    ready=true;place();upload(base);
  }
  void impact(){
    float t=float(GetTickCount64()-start)/float(duration);
    if(!ready||t>=1||sel<0||sel>=int(cells.size())){
      animating=false;KillTimer(win,2);if(ready)upload(base);return;
    }
    auto r=cells[sel];frame.size(base.w,base.h);
    if(!frame.bits)return;
    memcpy(frame.bits,base.bits,size_t(base.w)*base.h*4);
    px::Bitmap bm(base.w,base.h,base.w*4,PixelFormat32bppPARGB,(BYTE*)frame.bits);
    px::Graphics g(&bm);
    int alpha=int(245*(1-t)*(1-t));
    auto color=dark?0x00abffff:0x00ffcf45;
    px::SolidBrush glow(px::Color((alpha<<24)|color));
    px::SolidBrush white(px::Color((alpha<<24)|0xffffff));
    px::SolidBrush accent(px::Color((alpha<<24)|(dark?0xd7a2ff:0x7bbf36)));
    float remain=1.f-(std::min)(1.f,t*3.5f);
    int target=r.X+r.Width/2;
    glideNow=target+int((glideFrom-target)*remain*remain*remain);
    g.FillRectangle(&accent,glideNow-d(9),r.Y+r.Height-d(4),d(18),d(2));
    int line=r.Y+d(1);
    g.FillRectangle(&glow,r.X+d(9),line,r.Width-d(18),d(2));
    int edge=r.X+int((r.Width-d(16))*t)+d(8);
    g.FillRectangle(&white,edge,line,d(3),d(3));
    for(int i=0;i<30;i++){
      float a=float(i*2.4+phase*.7);
      float q=1-(1-t)*(1-t);
      int x=(i%2?r.X:r.GetRight())+int(cos(a)*q*d(13+i%19));
      int y=(i%3?line:r.GetBottom()-d(4))-int((5+abs(sin(a))*d(32))*q)+int(d(19)*t*t);
      int z=d(i%4?2:4);
      auto brush=i%3==0?&white:i%3==1?&accent:&glow;
      g.FillRectangle(brush,x,y,z,z);
      if(i%5==0){g.FillRectangle(brush,x-z,y,z*3,z);g.FillRectangle(brush,x,y-z,z,z*3);}
    }
    for(int i=0;i<6;i++){
      int x=base.w-d(32+i*19),y=d(28+i%3*7)-int(d(20)*t);
      g.FillRectangle(&white,x-d(3),y,d(8),d(2));g.FillRectangle(&white,x,y-d(3),d(2),d(8));
    }
    g.Flush(px::FlushIntentionSync);upload(frame);
  }
  static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto self=reinterpret_cast<WeaselPanel*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(!self)return DefWindowProcW(h,msg,w,l);
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_TIMER){
      if(w==3)self->blast();
      if(w==2)self->impact();
      if(w==1)self->ShowWindow(SW_HIDE);
      return 0;
    }
    if(msg==WM_SETTINGCHANGE||msg==WM_THEMECHANGED){
      self->dark=self->readTheme();if(self->ready)self->paint();
    }
    if(msg==WM_LBUTTONUP || msg==WM_MOUSEWHEEL){
      auto cb=self->ui.uiCallback();if(!cb)return 0;
      if(msg==WM_MOUSEWHEEL){bool down=GET_WHEEL_DELTA_WPARAM(w)<0;cb(nullptr,nullptr,nullptr,&down);}
      else for(size_t i=0;i<self->cells.size();i++)
        if(self->cells[i].Contains(GET_X_LPARAM(l),GET_Y_LPARAM(l))){cb(&i,nullptr,nullptr,nullptr);break;}
      return 0;
    }
    if(msg==WM_NCDESTROY)self->win=nullptr;
    return CallWindowProcW(self->old,h,msg,w,l);
  }
 public:
  explicit WeaselPanel(UI& u):ui(u){}
  ~WeaselPanel(){ReleaseAllResources();}
  bool Create(HWND parent,bool mode){
    if(IsWindow())return true;
    owner=parent;preview=mode;
    px::GdiplusStartupInput input;
    if(!token && px::GdiplusStartup(&token,&input,nullptr)!=px::Ok)return false;
    if(pixels.empty()){
      HMODULE mod{};
      GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&proc),&mod);
      auto res=FindResourceW(mod,MAKEINTRESOURCEW(31415),RT_RCDATA);
      if(!res)return false;
      stream=SHCreateMemStream((BYTE*)LockResource(LoadResource(mod,res)),SizeofResource(mod,res));
      if(!stream)return false;
      atlas.reset(px::Bitmap::FromStream(stream));
      if(!atlas||atlas->GetLastStatus()!=px::Ok)return false;
      auto decoded=std::make_unique<px::Bitmap>(atlas->GetWidth(),atlas->GetHeight(),PixelFormat32bppPARGB);
      {
        px::Graphics decode(decoded.get());
        decode.SetCompositingMode(px::CompositingModeSourceCopy);
        decode.DrawImage(atlas.get(),0,0,(INT)atlas->GetWidth(),(INT)atlas->GetHeight());
      }
      px::Rect bounds(0,0,1774,887);
      px::BitmapData data{};
      if(decoded->LockBits(&bounds,px::ImageLockModeRead,PixelFormat32bppPARGB,&data)!=px::Ok)return false;
      pixels.resize(1774*887);
      for(int y=0;y<887;y++)memcpy(pixels.data()+y*1774,(BYTE*)data.Scan0+y*data.Stride,1774*4);
      decoded->UnlockBits(&data);
      atlas.reset();
    }
    win=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,L"STATIC",L"BlockPinyin",WS_POPUP|SS_NOTIFY,0,0,1,1,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!win)return false;
    SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)this);
    old=(WNDPROC)SetWindowLongPtrW(win,GWLP_WNDPROC,(LONG_PTR)proc);
    dark=readTheme();dpi=GetDeviceCapsForPanel();ready=false;
    if(preview)RepositionPreview();
    return true;
  }
  int GetDeviceCapsForPanel(){
    HDC dc=GetDC(nullptr);int n=GetDeviceCaps(dc,LOGPIXELSX);ReleaseDC(nullptr,dc);
    return n?n:96;
  }
  void ReleaseAllResources(){
    DestroyWindow();atlas.reset();if(stream)stream->Release();stream=nullptr;
    if(token)px::GdiplusShutdown(token);token=0;
  }
  void Strike(){
    loadSettings();if(!enableBurst)return;
    if(!IsWindow()||IsRectEmpty(&work)||(caret.left==0&&caret.bottom==0))return;
    if(!fx)fx=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,L"STATIC",L"",WS_POPUP,0,0,1,1,win,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!fx)return;
    origin={caret.left,(caret.top+caret.bottom)/2};
    night=readTheme();strike=GetTickCount64();SetTimer(win,3,16,nullptr);
  }
  void DestroyWindow(){animating=false;glideNow=0;if(fx)::DestroyWindow(fx);fx=nullptr;if(IsWindow())::DestroyWindow(win);win=nullptr;}
  HWND hwnd() const{return win;}
  bool IsWindow()const{return win&&::IsWindow(win);}
  bool GetIsReposition(){return above;}
  void SetPreviewMode(bool b){preview=b;}
  void RepositionPreview(){if(owner)GetWindowRect(owner,&caret);MoveTo(caret);}
  void MoveTo(RECT r){
    caret=r;monitor();
    using DpiFn=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
    static auto fn=(DpiFn)GetProcAddress(GetModuleHandleW(L"shcore.dll"),"GetDpiForMonitor");
    UINT dx=0,dy=0;
    if(fn&&SUCCEEDED(fn(MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),0,&dx,&dy))&&dx&&dx!=dpi){
      dpi=dx;if(ready)paint();
    }
    if(ready){place();SetWindowPos(win,HWND_TOPMOST,pos.x,pos.y,0,0,SWP_NOACTIVATE|SWP_NOSIZE);}
  }
  void ShowWindow(int how){
    KillTimer(win,1);counting=false;
    if(how==SW_HIDE){animating=false;glideNow=0;KillTimer(win,2);::ShowWindow(win,how);return;}
    if(!IsWindowVisible(win)){bool next=readTheme();if(next!=dark){dark=next;ready=false;}}
    if(!ready)paint();
    if(ready)::ShowWindow(win,SW_SHOWNOACTIVATE);
  }
  void ShowWithTimeout(size_t ms){ShowWindow(SW_SHOWNA);counting=true;SetTimer(win,1,(UINT)ms,nullptr);}
  bool IsCountingDown()const{return counting;}
  void Refresh(){
    if(counting){KillTimer(win,1);counting=false;}
    paint();
    if(!ready){ShowWindow(SW_HIDE);return;}
    if(!enableImpact){KillTimer(win,2);animating=false;return;}
    if(!cells.empty()&&!preview){
      start=GetTickCount64();phase=(phase+1)%64;
      if(sel>=0&&sel<int(cells.size())){
        auto r=cells[sel];
        glideFrom=glideNow>0&&glideNow<base.w?glideNow:r.X+r.Width/2;
      }
      if(!animating)animating=SetTimer(win,2,16,nullptr)!=0;
    }
  }
};
}




