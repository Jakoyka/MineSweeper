#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
using namespace Gdiplus;

const int W=455, H=591, N=9, MINES=10;
struct Cell { bool mine, open, flag; int n; } g[N][N];
bool started, over, won; int flags, secs, boomX, boomY;
ULONGLONG t0; float S=1;
HWND hwnd; Image* face; FontFamily *titleF, *bodyF;

bool in(int x,int y){ return x>=0&&y>=0&&x<N&&y<N; }
void reset(){ ZeroMemory(g,sizeof g); started=over=won=false; flags=secs=0; boomX=boomY=-1; }
void place(int sx,int sy){
  for(int m=0;m<MINES;){ int x=rand()%N,y=rand()%N;
    if(g[y][x].mine||(abs(x-sx)<=1&&abs(y-sy)<=1)) continue;
    g[y][x].mine=true; m++; }
  for(int y=0;y<N;y++)for(int x=0;x<N;x++)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
    if(in(x+i,y+j)&&g[y+j][x+i].mine) g[y][x].n++;
  started=true; t0=GetTickCount64();
}
void openCell(int x,int y){
  if(!in(x,y)||g[y][x].open||g[y][x].flag||over) return;
  g[y][x].open=true;
  if(g[y][x].mine){ over=true; boomX=x; boomY=y; return; }
  if(!g[y][x].n) for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++) openCell(x+i,y+j);
}
void checkWin(){
  if(over) return;
  int c=0; for(auto&r:g)for(auto&k:r) c+=k.open;
  if(c==N*N-MINES){ over=won=true; flags=MINES; for(auto&r:g)for(auto&k:r) k.flag=k.mine; }
}
void click(int x,int y){
  if(over||g[y][x].flag) return;
  if(!started) place(x,y);
  if(g[y][x].open){ // chord: click a satisfied number
    int f=0; for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++) if(in(x+i,y+j)) f+=g[y+j][x+i].flag;
    if(g[y][x].n&&f==g[y][x].n) for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++) openCell(x+i,y+j);
  } else openCell(x,y);
  checkWin();
}

// corners: bit 1 top-left, 2 top-right, 4 bottom-right, 8 bottom-left
void box(Graphics&gr,Color c,REAL x,REAL y,REAL w,REAL h,REAL r,int corners=15){
  GraphicsPath p; REAL d=r*2;
  if(corners&1) p.AddArc(x,y,d,d,180,90); else p.AddLine(x,y,x,y);
  if(corners&2) p.AddArc(x+w-d,y,d,d,270,90); else p.AddLine(x+w,y,x+w,y);
  if(corners&4) p.AddArc(x+w-d,y+h-d,d,d,0,90); else p.AddLine(x+w,y+h,x+w,y+h);
  if(corners&8) p.AddArc(x,y+h-d,d,d,90,90); else p.AddLine(x,y+h,x,y+h);
  p.CloseFigure(); SolidBrush b(c); gr.FillPath(&b,&p);
}
void text(Graphics&gr,const wchar_t*s,FontFamily*f,REAL size,Color c,REAL x,REAL y,bool center=true){
  Font font(f,size,FontStyleRegular,UnitPixel); SolidBrush b(c);
  StringFormat sf(StringFormat::GenericTypographic());
  sf.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear); sf.SetLineAlignment(StringAlignmentCenter);
  gr.DrawString(s,-1,&font,PointF(x,y),&sf,&b);
}
void bomb(Graphics&gr,Color c,REAL cx,REAL cy){
  PointF p[32];
  for(int i=0;i<32;i++){ int k=i%4; REAL r=(k<2)?12.5f:9.5f, a=(i-0.5f)*6.2831853f/32;
    p[i]=PointF(cx+r*cosf(a),cy+r*sinf(a)); }
  SolidBrush b(c); gr.FillPolygon(&b,p,32);
}
void draw(){
  int w=(int)(W*S+.5f), h=(int)(H*S+.5f);
  BITMAPINFO bi={}; bi.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
  void* bits; HDC screen=GetDC(0), dc=CreateCompatibleDC(screen);
  HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,0,0), old=(HBITMAP)SelectObject(dc,bmp);
  {
    Bitmap surf(w,h,w*4,PixelFormat32bppPARGB,(BYTE*)bits); Graphics gr(&surf);
    gr.SetSmoothingMode(SmoothingModeAntiAlias); gr.SetPixelOffsetMode(PixelOffsetModeHalf);
    gr.SetTextRenderingHint(TextRenderingHintAntiAlias); gr.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    gr.ScaleTransform(S,S);
    Color black(255,0,0,0), white(255,255,255,255), red(255,0xB3,0x3A,0x31);
    box(gr,black,0,0,W,163,26,1); // header only, so no black fringe around the white panel
    // window controls, square top-right corner
    box(gr,Color(255,0x65,0x1F,0x1A),324,0,43.7f,43,26,0);
    box(gr,Color(255,0x87,0x2A,0x23),367.5f,0,43.7f,43,26,0);
    box(gr,red,411,0,44,43,26,0);
    box(gr,white,0,137,W,H-137,26);
    text(gr,L"MineSweeper",titleF,18,white,14,24,false);
    wchar_t s[32];
    text(gr,L"Bombs",bodyF,21,white,109,72);
    swprintf(s,32,L"%d/%d",flags,MINES); text(gr,s,bodyF,21,white,109,97);
    text(gr,over?(won?L"You won":L"Boom"):L"Time",bodyF,21,white,354,72);
    swprintf(s,32,L"%d:%02d",secs/60,secs%60); text(gr,s,bodyF,21,white,354,97);
    gr.DrawImage(face,RectF(185,55,85,85.0f*face->GetHeight()/face->GetWidth()));
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
      Cell&k=g[y][x]; REAL px=13+x*48.1f, py=150+y*48.1f;
      int cr=(!x&&!y)?1:(x==N-1&&!y)?2:(x==N-1&&y==N-1)?4:(!x&&y==N-1)?8:0;
      bool shown=over&&!won&&k.mine;
      Color back=(x==boomX&&y==boomY)?Color(255,0x65,0x1F,0x1A):k.flag?red:(k.open||shown)?white:Color(255,0xD9,0xD9,0xD9);
      // rounded on the grid's outer corners, nearly square elsewhere
      GraphicsState st=gr.Save();
      box(gr,back,px,py,44,44,cr?14.0f:2.0f,cr?cr:15);
      gr.Restore(st);
      if(k.flag||shown) bomb(gr,(x==boomX&&y==boomY)?white:black,px+22,py+22);
      if(over&&!won&&k.flag&&!k.mine){ Pen pen(white,4); gr.DrawLine(&pen,px+8,py+8,px+36,py+36); gr.DrawLine(&pen,px+36,py+8,px+8,py+36); }
      if(k.open&&!k.mine&&k.n){ swprintf(s,32,L"%d",k.n); text(gr,s,bodyF,25,black,px+22,py+23); }
    }
  }
  SIZE sz={w,h}; POINT zero={0,0}; BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
  UpdateLayeredWindow(hwnd,screen,0,&sz,dc,&zero,0,&bf,ULW_ALPHA);
  SelectObject(dc,old); DeleteObject(bmp); DeleteDC(dc); ReleaseDC(0,screen);
}
LRESULT CALLBACK proc(HWND hw,UINT msg,WPARAM wp,LPARAM lp){
  if(msg==WM_DESTROY){ PostQuitMessage(0); return 0; }
  if(msg==WM_TIMER){ if(started&&!over){ int s=(int)((GetTickCount64()-t0)/1000); if(s!=secs){ secs=s; draw(); } } return 0; }
  if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK||msg==WM_RBUTTONDOWN||msg==WM_RBUTTONDBLCLK){
    bool left=msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK;
    float x=GET_X_LPARAM(lp)/S, y=GET_Y_LPARAM(lp)/S;
    if(y<43&&x>=324){
      if(left){ if(x>=411) DestroyWindow(hw); else if(x<367.5f) ShowWindow(hw,SW_MINIMIZE); }
    } else if(y<137){
      if(left){ if(x>=185&&x<270&&y>=55){ reset(); draw(); }
                else { ReleaseCapture(); SendMessage(hw,WM_NCLBUTTONDOWN,HTCAPTION,0); } }
    } else if(x>=13&&y>=150){
      int cx=(int)((x-13)/48.1f), cy=(int)((y-150)/48.1f);
      if(in(cx,cy)){
        if(left) click(cx,cy);
        else if(!over&&!g[cy][cx].open){ g[cy][cx].flag^=1; flags+=g[cy][cx].flag?1:-1; }
        draw();
      }
    }
    return 0;
  }
  return DefWindowProc(hw,msg,wp,lp);
}
void* res(int id,DWORD&size){
  HRSRC r=FindResource(0,MAKEINTRESOURCE(id),RT_RCDATA); size=SizeofResource(0,r);
  return LockResource(LoadResource(0,r));
}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,PWSTR,int){
  SetProcessDPIAware(); srand((unsigned)GetTickCount64());
  GdiplusStartupInput in_; ULONG_PTR tok; GdiplusStartup(&tok,&in_,0);
  static PrivateFontCollection tf, bf;
  DWORD n; void* p=res(2,n); tf.AddMemoryFont(p,n); p=res(3,n); bf.AddMemoryFont(p,n);
  static FontFamily a,b; int got; tf.GetFamilies(1,&a,&got); bf.GetFamilies(1,&b,&got); titleF=&a; bodyF=&b;
  p=res(4,n); HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,n); memcpy(GlobalLock(mem),p,n); GlobalUnlock(mem);
  IStream* st; CreateStreamOnHGlobal(mem,TRUE,&st); face=Image::FromStream(st);
  RECT wa; SystemParametersInfo(SPI_GETWORKAREA,0,&wa,0);
  HDC dc=GetDC(0); S=GetDeviceCaps(dc,LOGPIXELSY)/96.0f; ReleaseDC(0,dc);
  float fit=(wa.bottom-wa.top)*0.9f/H; if(S>fit) S=fit;
  WNDCLASS wc={}; wc.style=CS_DBLCLKS; wc.lpfnWndProc=proc; wc.hInstance=hi; wc.lpszClassName=L"ms";
  wc.hCursor=LoadCursor(0,IDC_ARROW); wc.hIcon=LoadIcon(hi,MAKEINTRESOURCE(1)); RegisterClass(&wc);
  hwnd=CreateWindowEx(WS_EX_LAYERED,L"ms",L"MineSweeper",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,
    (wa.left+wa.right-(int)(W*S))/2,(wa.top+wa.bottom-(int)(H*S))/2,(int)(W*S),(int)(H*S),0,0,hi,0);
  reset(); draw(); ShowWindow(hwnd,SW_SHOW); SetTimer(hwnd,1,200,0);
  MSG m; while(GetMessage(&m,0,0,0)>0) DispatchMessage(&m);
  return 0;
}
