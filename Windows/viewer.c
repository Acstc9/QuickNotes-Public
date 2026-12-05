// QuickNotes, native Win32 x64. No CRT, browser, or background runtime.
typedef unsigned short W;
typedef unsigned int U;
typedef void *H;
typedef unsigned long long UP;
typedef long long L;
#define API __declspec(dllimport)
typedef struct {int x,y;} Point;
typedef struct {int l,t,r,b;} Rect;
typedef struct {H hwnd;U msg;UP wp;L lp;U time;Point pt;U priv;} Msg;
typedef struct {U style;L (*proc)(H,U,UP,L);int a,b;H inst,icon,cursor,bg;const W *menu,*name;} Class;
typedef struct {H dc;int erase;Rect r;int restore,update;unsigned char reserved[32];} Paint;
typedef struct {U size;H hwnd;U id,flags,msg;H icon;W tip[128];U state,mask;W info[256];U ver;W title[64];U infoFlags;unsigned char guid[16];H balloon;} Tray;
typedef struct {U size,mask;int min,max;U page;int pos,track;} Scroll;
_Static_assert(sizeof(Tray)==976 && sizeof(Msg)==48 && sizeof(Class)==72 && sizeof(Paint)==72,"Win64 ABI");
API H GetModuleHandleW(const W*),CreateMutexW(H,int,const W*),CreateThread(H,UP,U(*)(void*),H,U,U*),GlobalAlloc(U,UP),GlobalLock(H);
API U GetLastError(void),GetEnvironmentVariableW(const W*,W*,U);
API void ExitProcess(U),Sleep(U);
API int CloseHandle(H),GlobalUnlock(H),MultiByteToWideChar(U,U,const char*,int,W*,int);
API H GlobalFree(H),CreateFileW(const W*,U,U,H,U,U,H);
API int ReadFile(H,void*,U,U*,H),WriteFile(H,const void*,U,U*,H);
API H LoadIconW(H,const W*),LoadCursorW(H,const W*),CreateWindowExW(U,const W*,const W*,U,int,int,int,int,H,H,H,H),CreatePopupMenu(void),BeginPaint(H,Paint*),SetClipboardData(U,H);
API unsigned short RegisterClassW(const Class*);
API U RegisterWindowMessageW(const W*);
API L DefWindowProcW(H,U,UP,L),DispatchMessageW(Msg*);
API int PostMessageW(H,U,UP,L),GetMessageW(Msg*,H,U,U),TranslateMessage(Msg*),ShowWindow(H,int),IsWindowVisible(H),SetForegroundWindow(H),SetWindowTextW(H,const W*),RegisterHotKey(H,int,U,U),UnregisterHotKey(H,int),MessageBoxW(H,const W*,const W*,U),GetCursorPos(Point*),AppendMenuW(H,U,UP,const W*),TrackPopupMenu(H,U,int,int,int,H,Rect*),DestroyMenu(H),InvalidateRect(H,Rect*,int),GetClientRect(H,Rect*),EndPaint(H,Paint*),FillRect(H,Rect*,H),SetScrollInfo(H,int,Scroll*,int),GetScrollInfo(H,int,Scroll*),OpenClipboard(H),EmptyClipboard(void),CloseClipboard(void),SetProcessDPIAware(void);
API short GetKeyState(int);
API int ScreenToClient(H,Point*),KillTimer(H,UP);
API UP SetTimer(H,UP,U,H);
API int DwmSetWindowAttribute(H,U,const void*,U);
static int bar=20,blink=1;
API void PostQuitMessage(int);
API int Shell_NotifyIconW(U,Tray*);
API H CreateCompatibleDC(H),CreateCompatibleBitmap(H,int,int),SelectObject(H,H),GetStockObject(int),CreateFontW(int,int,int,int,int,U,U,U,U,U,U,U,U,const W*);
API int DeleteObject(H),DeleteDC(H),BitBlt(H,int,int,int,int,H,int,int,U),SetBkMode(H,int),GetTextExtentPoint32W(H,const W*,int,Point*),TextOutW(H,int,int,const W*,int),MoveToEx(H,int,int,Point*),LineTo(H,int,int),GetDeviceCaps(H,int),GetTextMetricsW(H,void*);
API U SetTextColor(H,U),SetTextAlign(H,U);
enum { PAPER_BRUSH=0, INK_BRUSH=4, INK_PEN=7, BODY_INK=0x262626 };
static H win,dc,fonts[3][129];
enum { MIN_SIZE=8, DEFAULT_SIZE=10, MAX_SIZE=40 };
static int fontSize=DEFAULT_SIZE;
static W sizePath[1024];
static Tray tray;
static U restart;
static W note[1048577],path[1024];
static int width,height,offset,total,px,online=-1,hasNote;
void *memset(void *p,int c,UP n){volatile unsigned char *d=p;while(n--)*d++=c;return p;}
void *memcpy(void *p,const void *s,UP n){volatile unsigned char *d=p;const unsigned char *a=s;while(n--)*d++=*a++;return p;}
static int length(const W*s){int n=0;while(s[n])n++;return n;}
static void copy(W*d,const W*s){while((*d++=*s++));}
static int bigger(int a,int b){return a>b?a:b;}
static void fail(const W*s);
#include "setup.h"
#include "net.h"
#include "math.h"
static Box measure(const W*s,int n,int size,int style,int draw,int x,int y){
 if(size<6)size=6;if(size>128)size=128;
 H *f=&fonts[style][size];
 if(!*f)*f=CreateFontW(-size,0,0,0,400,style==1,0,0,1,0,0,5,0,style==2?L"Arial":L"Cambria Math");
 SelectObject(dc,*f);
 Point p={0};int tm[16]={0};GetTextMetricsW(dc,tm);
 if(n>0)GetTextExtentPoint32W(dc,s,n,&p);
 if(draw&&n>0)TextOutW(dc,x,y,s,n);
 if(style!=2)return (Box){p.x,(size*9+9)/10,(size*3+9)/10};
 return (Box){p.x,tm[1],tm[2]};
}
static Box glyph(const W*s,int n,int size,int italic,int draw,int x,int y){return measure(s,n,size,italic?1:0,draw,x,y);}
static void line(int x,int y,int a,int b){MoveToEx(dc,x,y,0);LineTo(dc,a,b);}
typedef struct {const W*s;int n,kind,x,size;} Piece;
static Piece row[4096];
static int count,up,down,cy,cx,rowMath,lineHeight=12;
static Box body;
static void flush(int force){
 if(!count){if(force)cy+=bigger(1,lineHeight/2);return;}
 // Use the font's own ascent and descent. Only math needs extra clearance.
 int gap=rowMath?bigger(1,px/12):0;
 int base=cy+gap+bigger(up,body.up);
 if(base+down>=0&&cy<height)for(int i=0;i<count;i++){
  Piece v=row[i];
  if(v.kind)formula(v.s,v.n,v.size,v.kind==2,1,v.x,base);
  else measure(v.s,v.n,v.size,2,1,v.x,base);
 }
 cy=base+bigger(down,body.down)+gap;
 count=up=down=rowMath=0;cx=px;
}
static void piece(const W*s,int n,int kind){
 int size=px,avail=bigger(1,width-2*px);
 if(count==4096||kind==2)flush(0);
 Box b=kind?formula(s,n,size,kind==2,0,0,0):measure(s,n,size,2,0,0,0);
 if(kind&&b.w>avail){size=bigger(8,(int)((L)size*avail/b.w));b=formula(s,n,size,kind==2,0,0,0);}
 if(count&&cx+b.w>width-px)flush(0);
 if(kind==2)cx=bigger(px,(width-b.w)/2);
 if(kind)rowMath=1;
 row[count++]=(Piece){s,n,kind,cx,size};
 up=bigger(up,b.up);down=bigger(down,b.down);cx+=b.w;
 if(kind==2)flush(0);
}
static int mathEnd(const W*s,int *skip,int *kind){
 int dollar=s[0]=='$',dbl=dollar&&s[1]=='$';
 if(!dollar&&!(s[0]=='\\'&&(s[1]=='('||s[1]=='[')))return 0;
 *skip=dollar&&!dbl?1:2;*kind=(dbl||(!dollar&&s[1]=='['))?2:1;
 for(int i=*skip;s[i]&&i<8192;i++){
  if(*kind==1&&s[i]=='\n')break;
  if(dollar&&s[i]=='$'&&(!dbl||s[i+1]=='$'))return i;
  if(!dollar&&s[i]=='\\'&&s[i+1]==(s[1]=='('?')':']'))return i;
  if(s[i]=='\\'&&s[i+1])i++;
 }
 return 0;
}
static void layout(void){
 body=measure(note,0,px,2,0,0,0);
 lineHeight=bigger(1,body.up+body.down);
 cx=px;cy=bar+px/2-offset;count=up=down=rowMath=0;
 const W*s=hasNote?note:L"";
 int block=0;
 while(*s){
  if(*s=='\r'){s++;continue;}
  if(*s=='\n'){if(!block)flush(1);block=0;s++;continue;}
  int skip,kind,end=mathEnd(s,&skip,&kind);
  if(end){piece(s+skip,end-skip,kind);s+=end+skip;block=kind==2;continue;}
  block=0;
  if(s[0]=='\\'&&s[1]=='$'){piece(s+1,1,0);s+=2;continue;}
  if(*s=='\t'){piece(L"    ",4,0);s++;continue;}
  int n=1;
  if(*s>=0xd800&&*s<=0xdbff&&s[1]>=0xdc00&&s[1]<=0xdfff)n=2;
  else if(*s>32&&*s<127&&*s!='$'&&*s!='\\')while(n<25&&s[n]>32&&s[n]<127&&s[n]!='$'&&s[n]!='\\')n++;
  piece(s,n,0);s+=n;
 }
 flush(0);total=cy+offset+px;
}
static void scrollTo(int pos){int max=bigger(0,total-height);offset=pos<0?0:pos>max?max:pos;InvalidateRect(win,0,0);}
// Five physical pixels across, independent of the note zoom.
// Draw after the text so the indicator never scrolls out of sight.
static void header(H target){
 Rect strip={0,0,width,bar};
 FillRect(target,&strip,GetStockObject(PAPER_BRUSH));
 int mid=bar/2;
 if(online>=0||blink){
  for(int j=-2;j<=2;j++){
   int half=(j==-2||j==2)?1:2;
   Rect row={mid-half,mid+j,mid+half+1,mid+j+1};
   FillRect(target,&row,GetStockObject(INK_BRUSH));
   if(!online&&j>=-1&&j<=1){
    int hole=1;
    Rect inner={mid-hole,mid+j,mid+hole+1,mid+j+1};
    FillRect(target,&inner,GetStockObject(PAPER_BRUSH));
   }
  }
 }
 H old=SelectObject(target,GetStockObject(INK_PEN));
 int x=width-mid;
 MoveToEx(target,x-3,mid-3,0);LineTo(target,x+4,mid+4);
 MoveToEx(target,x-3,mid+3,0);LineTo(target,x+4,mid-4);
 SelectObject(target,old);
}
static void refreshHeader(H h){
 Rect r;GetClientRect(h,&r);r.b=bar;InvalidateRect(h,&r,0);
}
static void connection(H h,int state){
 KillTimer(h,1);
 if(state==1)SetTimer(h,2,10000,0);
 else KillTimer(h,2);
 if(online!=state){online=state;refreshHeader(h);}
}
static void paint(H hwnd){
 Paint p;H out=BeginPaint(hwnd,&p);Rect r;GetClientRect(hwnd,&r);width=r.r;height=r.b;
 if(p.r.b<=bar){header(out);EndPaint(hwnd,&p);return;}
 if(width>0&&height>0){
  dc=CreateCompatibleDC(out);H bm=CreateCompatibleBitmap(out,width,height),old=SelectObject(dc,bm);
  bar=bigger(20,(20*GetDeviceCaps(out,88)+48)/96);
  px=bigger(8,(fontSize*GetDeviceCaps(out,88)+48)/96);
  SetBkMode(dc,1);SetTextAlign(dc,24);SetTextColor(dc,BODY_INK);
  SelectObject(dc,GetStockObject(INK_PEN)); // Black pen for fractions and radicals
  FillRect(dc,&r,GetStockObject(PAPER_BRUSH));layout();
  if(offset>bigger(0,total-height)){offset=bigger(0,total-height);FillRect(dc,&r,GetStockObject(PAPER_BRUSH));layout();}
  header(dc);
  BitBlt(out,0,0,width,height,dc,0,0,0xcc0020);SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);
 }
 EndPaint(hwnd,&p);
}
static void cache(int save){
 if(!path[0])return;
 H f=CreateFileW(path,save?0x40000000:0x80000000,1,0,save?2:3,0x80,0);
 if(f==(H)-1)return;
 U n=0;
 if(save)WriteFile(f,note,length(note)*2,&n,0);
 else if(ReadFile(f,note,sizeof(note)-2,&n,0)){note[n/2]=0;hasNote=1;}
 CloseHandle(f);
}
static void sizeSetting(int save){
 if(!sizePath[0])return;
 H f=CreateFileW(sizePath,save?0x40000000:0x80000000,1,0,save?2:3,0x80,0);
 if(f==(H)-1)return;
 U bytes=0;int value=0;
 if(save)WriteFile(f,&fontSize,sizeof(fontSize),&bytes,0);
 else if(ReadFile(f,&value,sizeof(value),&bytes,0)&&bytes==sizeof(value)&&value>=MIN_SIZE&&value<=MAX_SIZE)fontSize=value;
 CloseHandle(f);
}
static void zoom(int value){
 if(value<MIN_SIZE)value=MIN_SIZE;
 if(value>MAX_SIZE)value=MAX_SIZE;
 if(value==fontSize)return;
 offset=(int)((L)offset*value/fontSize);
 fontSize=value;sizeSetting(1);InvalidateRect(win,0,0);
}
static void copySource(void){
 if(!hasNote||!OpenClipboard(win))return;
 UP n=(length(note)+1)*2;H h=GlobalAlloc(2,n);W*d=h?GlobalLock(h):0;
 if(d){memcpy(d,note,n);GlobalUnlock(h);EmptyClipboard();if(SetClipboardData(13,h))h=0;}
 if(h)GlobalFree(h);CloseClipboard();
}
static void toggle(void){if(IsWindowVisible(win))ShowWindow(win,0);else{ShowWindow(win,9);SetForegroundWindow(win);}}
static int addTray(void){return Shell_NotifyIconW(0,&tray);}
static L proc(H h,U m,UP w,L l){
 if(restart&&m==restart){if(!addTray())ShowWindow(h,9);return 0;}
 switch(m){
 // Draw the entire frame ourselves. Retain native drag and edge resizing.
 case 0x83:return 0; // WM_NCCALCSIZE
 case 0x85:return 0;
 case 0x86:return 1;
 case 0x84:{
  Point pt={(short)l,(short)(l>>16)};Rect r;
  ScreenToClient(h,&pt);GetClientRect(h,&r);
  int left=pt.x<4,right=pt.x>=r.r-4;
  if(pt.y<4)return left?13:right?14:12;
  if(pt.y>=r.b-4)return left?16:right?17:15;
  if(left)return 10;
  if(right)return 11;
  if(pt.y<bar&&pt.x<r.r-bar)return 2;
  return 1;
 }
 case 0x201:{
  Rect r;GetClientRect(h,&r);
  if((short)(l>>16)<bar&&(short)l>=r.r-bar)ShowWindow(h,0);
  return 0;
 }
 case 0x113:
  if(w==1&&online<0){blink=!blink;refreshHeader(h);}
  if(w==2)connection(h,0);
  return 0;
 case 0x218:
  if(w==4||w==18)connection(h,0);
  return 1;
 case 0x10:ShowWindow(h,0);return 0;
 case 0x112:if((w&0xfff0)==0xf020){ShowWindow(h,0);return 0;}break;
 case 0x312:toggle();return 0;
 case 0x8100:
  if(l==0x202)toggle();
  if(l==0x205){Point p;GetCursorPos(&p);H menu=CreatePopupMenu();AppendMenuW(menu,0,1,L"Exit");SetForegroundWindow(h);
   int id=TrackPopupMenu(menu,0x102,p.x,p.y,0,h,0);DestroyMenu(menu);PostMessageW(h,0,0,0);if(id==1)PostQuitMessage(0);}
  return 0;
 case 0x8101:{int keep=0;if(!__atomic_load_n(&pendingNote,__ATOMIC_ACQUIRE))return 0;if(hasNote){
   int i=0;while(note[i]&&note[i]==incoming[i])i++;
   if(!note[i])keep=offset; // Appending text should not interrupt reading.
   if(note[i]==incoming[i]){__atomic_store_n(&pendingNote,0,__ATOMIC_RELEASE);return 0;}
  }
  copy(note,incoming);__atomic_store_n(&pendingNote,0,__ATOMIC_RELEASE);hasNote=1;cache(1);scrollTo(keep);return 0;}
 case 0x8102:connection(h,(int)w);return 0;
 case 0x14:return 1;
 case 0xf:paint(h);return 0;
 case 5:InvalidateRect(h,0,0);break;
 case 0x20a:
  if(w&8){
   static int wheel;
   wheel+=(short)(w>>16);
   zoom(fontSize+wheel/120);wheel%=120;return 0;
  }
  scrollTo(offset-(short)(w>>16)*lineHeight*3/120);return 0;
 case 0x100:
  if(GetKeyState(17)<0){
   if(w==0xbb||w==0x6b){zoom(fontSize+1);return 0;}
   if(w==0xbd||w==0x6d){zoom(fontSize-1);return 0;}
   if(w=='0'||w==0x60){zoom(DEFAULT_SIZE);return 0;}
  }
  switch(w){case 27:ShowWindow(h,0);break;case 38:scrollTo(offset-lineHeight);break;case 40:scrollTo(offset+lineHeight);break;case 33:scrollTo(offset-bigger(1,height-bar-lineHeight));break;case 34:scrollTo(offset+bigger(1,height-bar-lineHeight));break;case 36:scrollTo(0);break;case 35:scrollTo(total);break;case 'C':if(GetKeyState(17)<0)copySource();break;}return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
static void fail(const W*s){MessageBoxW(0,s,L"QuickNotes",16);ExitProcess(1);}
void mainCRTStartup(void){
 SetProcessDPIAware();
 H mutex=CreateMutexW(0,0,L"Local\\QuickNotes.Native");
 if(mutex&&GetLastError()==183)fail(L"Already running. Press Ctrl+Alt+N.");
 U n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,960);
 if(!n||n>=960)fail(L"Cannot locate LocalAppData.");
 setupMac(n);
 copy(sizePath,path);copy(sizePath+n,L"\\QuickNotes-Public-size.dat");sizeSetting(0);
 copy(path+n,L"\\QuickNotes-Public-");
 copy(path+length(path),macIP);
 copy(path+length(path),L"-last.txt");
 cache(0);
 H inst=GetModuleHandleW(0),icon=LoadIconW(0,(W*)32516);
 Class c={3,proc,0,0,inst,icon,LoadCursorW(0,(W*)32512),GetStockObject(PAPER_BRUSH),0,L"QuickNotesNative"};
 if(!RegisterClassW(&c))fail(L"Cannot register window.");
 win=CreateWindowExW(8,c.name,L"QuickNotes",0x800c0000,120,120,650,440,0,0,inst,0);
 if(!win)fail(L"Cannot create window.");
 // Disable the system frame and its accent border where supported.
 U disabled=1,noBorder=0xfffffffeu,square=1;
 DwmSetWindowAttribute(win,2,&disabled,4);
 DwmSetWindowAttribute(win,34,&noBorder,4);
 DwmSetWindowAttribute(win,33,&square,4);
 SetTimer(win,1,480,0);
 restart=RegisterWindowMessageW(L"TaskbarCreated");
 tray.size=sizeof(tray);tray.hwnd=win;tray.id=1;tray.flags=7;tray.msg=0x8100;tray.icon=icon;copy(tray.tip,L"QuickNotes  |  Ctrl+Alt+N");
 if(!addTray())fail(L"Cannot create tray icon.");
 if(!RegisterHotKey(win,1,0x4003,'N'))MessageBoxW(win,L"Ctrl+Alt+N is busy. Click the tray icon instead.",L"QuickNotes",48);
 ShowWindow(win,5);
 H thread=CreateThread(0,0,pollWorker,0,0,0);
 if(!thread){Shell_NotifyIconW(2,&tray);fail(L"Cannot start sync.");}
 CloseHandle(thread);
 Msg msg;while(GetMessageW(&msg,0,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 UnregisterHotKey(win,1);Shell_NotifyIconW(2,&tray);ExitProcess(0);
}
