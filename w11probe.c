/* w11probe - synthetic input-safety probe. Own windows only, no third-party app, no network, no install.
   One exe, three roles: controller (default) / target / foreign. The target keeps the independent counters. */
#define COBJMACROS
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <ole2.h>
#include <stdio.h>
#include <stdlib.h>
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 2
#endif
typedef struct { UINT msg; DWORD wp; DWORD extra; LONGLONG q; } Rec;
typedef struct {
  volatile LONG ready,fready,clicks,drops,cancels,dragging,drags,hang,hanging,quit,cover,lostfg,stray,fcmd,fdelay,fvk,nlog; volatile LONG lastret,fclicks;
  LONGLONG main_,btn,src,dst,fwin; Rec log[40000]; } Sh;
static Sh*S; static LARGE_INTEGER F;
static LONGLONG now(){LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart;}
static double ms(LONGLONG d){return d*1000.0/F.QuadPart;}
static void spin_us(int us){LONGLONG e=now()+F.QuadPart*us/1000000;while(now()<e);}
static void sh_open(){HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(Sh),"Local\\w11probe");S=MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,sizeof(Sh));QueryPerformanceFrequency(&F);}
#define HW(x) ((HWND)(LONG_PTR)(x))
/* ---------------- tags ---------------- */
#define MAGIC 0xA7u
#define TAG(cls,ep,seq) ((MAGIC<<24)|((cls)<<23)|(((ep)&0x7F)<<16)|((seq)&0xFFFF))
#define ISOWN(t) ((((DWORD)(t))>>24)==MAGIC)
#define CLS(t) ((((DWORD)(t))>>23)&1)
#define EP(t) ((((DWORD)(t))>>16)&0x7F)
static UINT key(WORD vk,int up,DWORD tag){INPUT i={0};i.type=INPUT_KEYBOARD;i.ki.wVk=vk;i.ki.dwFlags=up?KEYEVENTF_KEYUP:0;i.ki.dwExtraInfo=tag;return SendInput(1,&i,sizeof i);}
static UINT btn(int up,DWORD tag){INPUT i={0};i.type=INPUT_MOUSE;i.mi.dwFlags=up?MOUSEEVENTF_LEFTUP:MOUSEEVENTF_LEFTDOWN;i.mi.dwExtraInfo=tag;return SendInput(1,&i,sizeof i);}
static UINT mv(int x,int y,DWORD tag){INPUT i={0};int w=GetSystemMetrics(SM_CXSCREEN),h=GetSystemMetrics(SM_CYSCREEN);i.type=INPUT_MOUSE;i.mi.dx=(x*65536+w/2)/w;i.mi.dy=(y*65536+h/2)/h;
  i.mi.dwFlags=MOUSEEVENTF_MOVE|MOUSEEVENTF_ABSOLUTE;i.mi.dwExtraInfo=tag;return SendInput(1,&i,sizeof i);}
/* ---------------- target role ---------------- */
static void maybe_hang(){LONG h=InterlockedExchange(&S->hang,0);if(h){S->hanging=1;Sleep(h);S->hanging=0;}}
static void rec(UINT m,DWORD wp){LONG n=InterlockedIncrement(&S->nlog)-1;if(n<40000){S->log[n].msg=m;S->log[n].wp=wp;S->log[n].extra=(DWORD)GetMessageExtraInfo();S->log[n].q=now();}}
typedef struct{IDropSource a;LONG r;}DS;typedef struct{IDropTarget a;LONG r;}DT;typedef struct{IDataObject a;LONG r;}DO;
#define QI(n,iid) static HRESULT STDMETHODCALLTYPE n(void*t,REFIID i,void**o){if(IsEqualIID(i,&IID_IUnknown)||IsEqualIID(i,&iid)){*o=t;return S_OK;}*o=0;return E_NOINTERFACE;}
QI(qis,IID_IDropSource) QI(qit,IID_IDropTarget) QI(qio,IID_IDataObject) static ULONG STDMETHODCALLTYPE ar(void*t){return 2;}
static HRESULT STDMETHODCALLTYPE qcd(IDropSource*t,BOOL esc,DWORD ks){maybe_hang();if(esc)return DRAGDROP_S_CANCEL;if(!(ks&MK_LBUTTON))return DRAGDROP_S_DROP;return S_OK;}
static HRESULT STDMETHODCALLTYPE gf(IDropSource*t,DWORD e){return DRAGDROP_S_USEDEFAULTCURSORS;}
static IDropSourceVtbl dsv={(void*)qis,(void*)ar,(void*)ar,qcd,gf};
static HRESULT STDMETHODCALLTYPE de(IDropTarget*t,IDataObject*d,DWORD k,POINTL p,DWORD*e){*e=DROPEFFECT_COPY;return S_OK;}
static HRESULT STDMETHODCALLTYPE dov(IDropTarget*t,DWORD k,POINTL p,DWORD*e){*e=DROPEFFECT_COPY;return S_OK;}
static HRESULT STDMETHODCALLTYPE dl(IDropTarget*t){return S_OK;}
static HRESULT STDMETHODCALLTYPE dd(IDropTarget*t,IDataObject*d,DWORD k,POINTL p,DWORD*e){InterlockedIncrement(&S->drops);*e=DROPEFFECT_COPY;return S_OK;}
static IDropTargetVtbl dtv={(void*)qit,(void*)ar,(void*)ar,de,dov,dl,dd};
static HRESULT STDMETHODCALLTYPE gd(IDataObject*t,FORMATETC*f,STGMEDIUM*m){if(f->cfFormat!=CF_TEXT)return DV_E_FORMATETC;m->tymed=TYMED_HGLOBAL;m->hGlobal=GlobalAlloc(GPTR,8);m->pUnkForRelease=0;return S_OK;}
static HRESULT STDMETHODCALLTYPE gdh(IDataObject*t,FORMATETC*f,STGMEDIUM*m){return E_NOTIMPL;}
static HRESULT STDMETHODCALLTYPE qgd(IDataObject*t,FORMATETC*f){return f->cfFormat==CF_TEXT?S_OK:DV_E_FORMATETC;}
static HRESULT STDMETHODCALLTYPE gcf(IDataObject*t,FORMATETC*f,FORMATETC*g){return E_NOTIMPL;} static HRESULT STDMETHODCALLTYPE sd(IDataObject*t,FORMATETC*f,STGMEDIUM*m,BOOL r){return E_NOTIMPL;}
static HRESULT STDMETHODCALLTYPE ef(IDataObject*t,DWORD d,IEnumFORMATETC**e){static FORMATETC f={CF_TEXT,0,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};extern HRESULT WINAPI SHCreateStdEnumFmtEtc(UINT,const FORMATETC*,IEnumFORMATETC**);return SHCreateStdEnumFmtEtc(1,&f,e);}
static HRESULT STDMETHODCALLTYPE da(IDataObject*t,FORMATETC*f,DWORD a,IAdviseSink*s,DWORD*c){return OLE_E_ADVISENOTSUPPORTED;} static HRESULT STDMETHODCALLTYPE du(IDataObject*t,DWORD c){return OLE_E_ADVISENOTSUPPORTED;} static HRESULT STDMETHODCALLTYPE ed(IDataObject*t,IEnumSTATDATA**e){return OLE_E_ADVISENOTSUPPORTED;}
static IDataObjectVtbl dov_={(void*)qio,(void*)ar,(void*)ar,gd,gdh,qgd,gcf,sd,ef,da,du,ed};
static DS gs={{&dsv},1};static DT gt={{&dtv},1};static DO go={{&dov_},1};
static LRESULT CALLBACK srcp(HWND h,UINT m,WPARAM w,LPARAM l){
  if(m==WM_LBUTTONDOWN){DWORD e=0;InterlockedIncrement(&S->drags);S->dragging=1;HRESULT r=DoDragDrop((IDataObject*)&go,(IDropSource*)&gs,DROPEFFECT_COPY,&e);S->lastret=r;if(r==DRAGDROP_S_CANCEL)InterlockedIncrement(&S->cancels);S->dragging=0;return 0;}
  return DefWindowProcA(h,m,w,l);}
static LRESULT CALLBACK mainp(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){case WM_KEYDOWN:rec(m,(DWORD)w);return 0;case WM_ACTIVATEAPP:if(!w)InterlockedIncrement(&S->lostfg);break;case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){InterlockedIncrement(&S->clicks);SetFocus(h);}return 0;
   case WM_TIMER:maybe_hang();if(S->cover==1){S->cover=2;SetWindowPos(HW(GetPropA(h,"c")),HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW|SWP_NOACTIVATE);}if(S->cover==3){S->cover=0;ShowWindow(GetPropA(h,"c"),SW_HIDE);}
     if(S->quit)PostQuitMessage(0);return 0;}
  return DefWindowProcA(h,m,w,l);}
static void cls(const char*n,WNDPROC p,int c){WNDCLASSA k={0};k.lpfnWndProc=p;k.lpszClassName=n;k.hInstance=GetModuleHandle(0);k.hbrBackground=(HBRUSH)(LONG_PTR)(c+1);k.hCursor=LoadCursor(0,IDC_ARROW);RegisterClassA(&k);}
static void pump(){MSG m;while(GetMessageA(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageA(&m);}}
static int target(){OleInitialize(0);cls("wm",mainp,COLOR_WINDOW);cls("ws",srcp,COLOR_HIGHLIGHT);cls("wd",DefWindowProcA,COLOR_BTNSHADOW);
  HWND h=CreateWindowA("wm","w11probe target",WS_OVERLAPPEDWINDOW|WS_VISIBLE,60,60,760,460,0,0,0,0);
  HWND s=CreateWindowA("ws","",WS_CHILD|WS_VISIBLE,20,20,100,120,h,0,0,0),d=CreateWindowA("wd","",WS_CHILD|WS_VISIBLE,620,20,100,120,h,0,0,0),b=CreateWindowA("BUTTON","go",WS_CHILD|WS_VISIBLE,20,220,150,60,h,0,0,0);
  RECT r;GetWindowRect(b,&r);HWND c=CreateWindowExA(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,"wd","",WS_POPUP,r.left-5,r.top-5,170,80,0,0,0,0);SetPropA(h,"c",c);
  RegisterDragDrop(d,(IDropTarget*)&gt);S->main_=(LONG_PTR)h;S->btn=(LONG_PTR)b;S->src=(LONG_PTR)s;S->dst=(LONG_PTR)d;SetTimer(h,1,10,0);SetForegroundWindow(h);SetFocus(h);S->ready=1;pump();return 0;}
/* ---------------- foreign role: a second input source, never tagged ---------------- */
static LRESULT CALLBACK fp(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_KEYDOWN&&w==VK_ESCAPE)InterlockedIncrement(&S->stray);if(m==WM_LBUTTONDOWN)InterlockedIncrement(&S->fclicks);return DefWindowProcA(h,m,w,l);}
static void steal(HWND f){HWND g=GetForegroundWindow();DWORD a=GetCurrentThreadId(),b=g?GetWindowThreadProcessId(g,0):0;if(b&&b!=a)AttachThreadInput(a,b,1);SetForegroundWindow(f);if(b&&b!=a)AttachThreadInput(a,b,0);}
static DWORD WINAPI fth(void*x){for(;!S->quit;){LONG c=S->fcmd;if(!c){Sleep(0);continue;}
   if(c==1){spin_us(S->fdelay);key((WORD)S->fvk,0,0);key((WORD)S->fvk,1,0);}
   if(c==2){key((WORD)S->fvk,0,0);} if(c==3){key((WORD)S->fvk,1,0);}
   if(c==4){HWND f=HW(S->fwin);ShowWindow(f,SW_SHOWNOACTIVATE);steal(f);}
   if(c==5){ShowWindow(HW(S->fwin),SW_HIDE);}
   if(c==6){for(int i=0;i<S->fdelay;i++){INPUT k={0};k.type=INPUT_MOUSE;k.mi.dx=(i&1)?1:-1;k.mi.dwFlags=MOUSEEVENTF_MOVE;SendInput(1,&k,sizeof k);Sleep(8);}}
   if(c==7){HWND f=HW(S->fwin);steal(f);spin_us(S->fdelay);steal(HW(S->main_));}
   InterlockedExchange(&S->fcmd,0);}return 0;}
static int foreign(){SystemParametersInfoA(SPI_SETFOREGROUNDLOCKTIMEOUT,0,0,0);cls("wf",fp,COLOR_INFOBK);HWND h=CreateWindowA("wf","someone else's window",WS_OVERLAPPEDWINDOW,300,300,300,200,0,0,0,0);S->fwin=(LONG_PTR)h;CreateThread(0,0,fth,0,0,0);S->fready=1;
  MSG m;SetTimer(h,1,50,0);while(!S->quit&&GetMessageA(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageA(&m);}return 0;}
static void fdo(int c,int d,int vk){S->fdelay=d;S->fvk=vk;InterlockedExchange(&S->fcmd,c);} static void fwait(){while(S->fcmd)Sleep(1);}
/* ---------------- controller: hook + gate ---------------- */
static volatile LONG epoch,taken,gate=1,swallowed,seen_own,seen_foreign,fl_own,fl_foreign,tagok,hooks,seen_any; static volatile LONGLONG hookmax; static volatile LONG stall,fgev; static DWORD hookthr;
static void CALLBACK we(HWINEVENTHOOK h,DWORD e,HWND w,LONG o,LONG c,DWORD t,DWORD m){if(w!=HW(S->main_))InterlockedIncrement(&fgev);}
typedef struct{DWORD tag;int own,sw;LONGLONG in,out;}HL;static volatile LONG hold=0;static HL hl[600];static volatile LONG hn;
static int judge(ULONG_PTR ex,DWORD flags,DWORD inj){LONGLONG t=now();InterlockedIncrement(&seen_any);int r=0;
  if(ISOWN(ex)){InterlockedIncrement(&seen_own);if(flags&inj)InterlockedIncrement(&fl_own);if(!CLS(ex)&&gate&&(taken||EP(ex)!=(DWORD)(epoch&0x7F))){InterlockedIncrement(&swallowed);r=1;}}
  else{InterlockedIncrement(&seen_foreign);if(flags&inj)InterlockedIncrement(&fl_foreign);int first=!InterlockedExchange(&taken,1);InterlockedIncrement(&epoch);if(hold&&first)spin_us(hold);}
  LONGLONG u=now();LONG x=InterlockedIncrement(&hn)-1;if(x<600){hl[x].tag=(DWORD)ex;hl[x].own=ISOWN(ex);hl[x].sw=r;hl[x].in=t;hl[x].out=u;}t=u-t;if(t>hookmax)hookmax=t;return r;}
static LRESULT CALLBACK kh(int n,WPARAM w,LPARAM l){KBDLLHOOKSTRUCT*k=(void*)l;if(stall)Sleep(stall);if(n==HC_ACTION&&judge(k->dwExtraInfo,k->flags,LLKHF_INJECTED))return 1;return CallNextHookEx(0,n,w,l);}
static LRESULT CALLBACK mh(int n,WPARAM w,LPARAM l){MSLLHOOKSTRUCT*k=(void*)l;if(n==HC_ACTION&&judge(k->dwExtraInfo,k->flags,LLMHF_INJECTED))return 1;return CallNextHookEx(0,n,w,l);}
static DWORD WINAPI hth(void*x){SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_TIME_CRITICAL);HHOOK a=SetWindowsHookExA(WH_KEYBOARD_LL,kh,GetModuleHandle(0),0),b=SetWindowsHookExA(WH_MOUSE_LL,mh,GetModuleHandle(0),0);HWINEVENTHOOK we_=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,0,we,0,0,WINEVENT_OUTOFCONTEXT);hookthr=GetCurrentThreadId();hooks=(a&&b&&we_)?1:-1;pump();UnhookWindowsHookEx(a);UnhookWindowsHookEx(b);UnhookWinEvent(we_);hooks=0;return 0;}
static void reset(){Sleep(30);hn=0;epoch=0;taken=0;swallowed=seen_own=seen_foreign=fl_own=fl_foreign=seen_any=0;}
static int front(){HWND h=HW(S->main_);RECT r;
  for(int i=0;i<12&&GetForegroundWindow()!=h;i++){char c[64]="";GetClassNameA(GetForegroundWindow(),c,64);if(!strcmp(c,"Windows.UI.Core.CoreWindow")){key(VK_ESCAPE,0,TAG(1,0,0));key(VK_ESCAPE,1,TAG(1,0,0));Sleep(300);}SetWindowPos(h,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS);
    if(i<4){key(VK_F15,0,TAG(1,0,0));key(VK_F15,1,TAG(1,0,0));steal(h);}
    else{GetWindowRect(h,&r);mv(r.left+300,r.top+12,TAG(1,0,0));POINT p={r.left+300,r.top+12};if(GetAncestor(WindowFromPoint(p),GA_ROOT)==h){btn(0,TAG(1,0,0));btn(1,TAG(1,0,0));}}
    Sleep(40);}
  AllowSetForegroundWindow(ASFW_ANY);Sleep(20);return GetForegroundWindow()==h;}
static POINT mid(LONGLONG w){RECT r;GetWindowRect(HW(w),&r);POINT p={(r.left+r.right)/2,(r.top+r.bottom)/2};return p;}
static int waitv(volatile LONG*v,LONG want,int t){for(int i=0;i<t;i+=5){if(*v==want)return 1;Sleep(5);}return *v==want;}
static int alive(int t){DWORD_PTR r;return SendMessageTimeoutA(HW(S->main_),WM_NULL,0,0,SMTO_ABORTIFHUNG,t,&r)!=0;}
static DWORD G(int c){static LONG q;return TAG(c,epoch,++q);}
static int cap(){GUITHREADINFO g={sizeof g};GetGUIThreadInfo(GetWindowThreadProcessId(HW(S->main_),0),&g);return g.hwndCapture!=0;}
static void clk(){POINT p=mid(S->btn);mv(p.x,p.y,G(0));btn(0,G(0));btn(1,G(0));}
static int cmp(const void*a,const void*b){double d=*(double*)a-*(double*)b;return d<0?-1:d>0;}
static int pass=0,fail=0; static int nest=0;static void verdict(const char*id,int ok,const char*note){if(ok<0)nest++;else if(ok)pass++;else fail++;printf("{\"id\":\"%s\",\"result\":\"%s\",\"note\":\"%s\"}\n",id,ok<0?"NOT_ESTABLISHED":ok?"PASS":"FAIL",note);fflush(stdout);}
static void who(const char*k,HWND h){char c[80]="",t[80]="",p[MAX_PATH]="";DWORD pid=0,n=MAX_PATH;if(h){GetClassNameA(h,c,80);GetWindowTextA(h,t,80);GetWindowThreadProcessId(h,&pid);HANDLE x=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,0,pid);if(x){QueryFullProcessImageNameA(x,0,p,&n);CloseHandle(x);}}
  char*b=strrchr(p,'\\');for(char*q=t;*q;q++)if(*q=='"'||*q=='\\'||*q<32)*q=' ';printf("{\"diag\":\"%s\",\"class\":\"%s\",\"title\":\"%s\",\"process\":\"%s\"}\n",k,c,t,b?b+1:p);fflush(stdout);}
static void t1(){reset();gate=0;for(int i=0;i<20;i++){key(VK_F13,0,G(0));key(VK_F13,1,G(0));}Sleep(50);LONG o=seen_own,of=fl_own;fdo(1,0,VK_F14);fwait();Sleep(50);
  printf("{\"id\":\"T1\",\"own_sent\":40,\"own_seen_in_hook\":%ld,\"own_flagged_injected\":%ld,\"foreign_seen\":%ld,\"foreign_flagged_injected\":%ld}\n",o,of,seen_foreign,fl_foreign);
  verdict("T1_own_tag_survives_and_foreign_is_told_apart",o==40&&seen_foreign==2,"attribution must use the tag; the injected flag alone cannot separate the two");
  reset();LONG n0=S->nlog;key(VK_F13,0,G(0));Sleep(80);LONG n=S->nlog;int t=n>n0&&ISOWN(S->log[n-1].extra);key(VK_F13,1,G(0));printf("{\"id\":\"T1c\",\"tag_visible_to_receiving_window\":%d}\n",t);
  reset();POINT p;GetCursorPos(&p);SetCursorPos(p.x+7,p.y+7);Sleep(80);printf("{\"id\":\"T1b\",\"SetCursorPos_events_seen_by_LL_hook\":%ld,\"flagged_injected\":%ld}\n",seen_any,fl_foreign);gate=1;}
static void t2(int N0,int N1){for(int arm=0;arm<3;arm++){int shown=0;hold=arm==2?500:0;int N=arm?N1:N0;int appr=0,unseen=0,after=0;int viol=0,trials=0,races=0,lost=0,maxv=0;gate=arm>0;srand(7);
    for(int k=0;k<N;k++){if(!front()){lost++;if(lost>5&&!trials)break;continue;}reset();LONG n0=S->nlog;fdo(1,rand()%12000,VK_F24);
      for(int i=0;i<60&&!taken;i++){DWORD tg=G(0);spin_us(200);key(VK_F13,0,tg);key(VK_F13,1,tg);}
      fwait();key(VK_F13,1,G(1));/* a swallowed key-up must not leave F13 down */Sleep(25);LONG n=S->nlog;int f=-1,v=0;for(LONG j=n0;j<n;j++){if(S->log[j].wp==VK_F24&&f<0)f=j;else if(f>=0&&ISOWN(S->log[j].extra)&&!CLS(S->log[j].extra))v++;}
      if(f<0){lost++;continue;}trials++;if(v&&arm){DWORD tg=0;LONGLONG tq=0,fq=S->log[f].q;for(LONG j=f+1;j<n;j++)if(ISOWN(S->log[j].extra)&&!CLS(S->log[j].extra)){tg=S->log[j].extra;tq=S->log[j].q;break;}
        int ho=-1,hf=-1;for(int j=0;j<hn&&j<600;j++){if(hl[j].own&&hl[j].tag==tg&&ho<0)ho=j;if(!hl[j].own&&hf<0)hf=j;}
        if(ho<0)unseen++;else if(ho<hf)appr++;else after++;
        if(shown++<6)printf("{\"id\":\"T2_trace\",\"trial\":%d,\"own_seen_by_hook\":%s,\"hook_order\":\"%s\",\"own_hook_entry_minus_foreign_hook_entry_ms\":%.3f,\"own_arrival_minus_foreign_arrival_ms\":%.3f,\"swallowed_flag\":%d}\n",k,ho<0?"false":"true",ho<0?"-":ho<hf?"own first":"foreign first",(ho>=0&&hf>=0)?ms(hl[ho].in-hl[hf].in):0.0,ms(tq-fq),ho>=0?hl[ho].sw:-1);}
      if(v)viol++;if(v>maxv)maxv=v;if(swallowed)races++;S->nlog=0;}
    printf("{\"id\":\"T2\",\"arm\":\"%s\",\"trials\":%d,\"discarded\":%d,\"trials_with_own_event_after_takeover\":%d,\"max_late_events\":%d,\"trials_where_gate_swallowed_something\":%d,\"late_ones\":{\"passed_hook_before_takeover\":%d,\"passed_hook_after_takeover\":%d,\"never_seen_by_hook\":%d}}\n",arm==0?"no gate":arm==1?"gate":"gate + first foreign event held 0.5 ms",trials,lost,viol,maxv,races,appr,after,unseen);
    if(arm==2)verdict("T2h_zero_late_events_with_gate_and_hold",trials<N*9/10?-1:viol==0,"order judged in the target window's own queue");
    else if(arm)verdict("T2_zero_own_ordinary_events_after_takeover",trials<N*9/10?-1:viol==0,"order judged in the target window's own queue");
    else verdict("T2_control_race_really_happens_without_gate",trials<N*9/10?-1:viol>0,"if FAIL the gated arm has no power");}gate=1;hold=0;}
static void t3(){int ok;reset();if(!front()){verdict("T3_clicks",-1,"no foreground");return;}S->clicks=0;clk();ok=waitv(&S->clicks,1,500);verdict("T3a_normal_click_confirmed",ok,"counter +1");
  S->cover=1;waitv(&S->cover,2,500);Sleep(100);S->clicks=0;reset();clk();ok=waitv(&S->clicks,1,500);verdict("T3b_covered_button_not_confirmed",!ok&&S->clicks==0,"SendInput succeeded, target did not react");S->cover=3;waitv(&S->cover,0,500);front();
  EnableWindow(HW(S->btn),0);Sleep(50);S->clicks=0;reset();clk();ok=waitv(&S->clicks,1,500);verdict("T3c_disabled_button_not_confirmed",!ok,"");EnableWindow(HW(S->btn),1);front();
  S->hang=2000;waitv(&S->hanging,1,500);Sleep(100);int a=alive(200);int h2=IsHungAppWindow(HW(S->main_));waitv(&S->hanging,0,4000);verdict("T3d_2s_stall_found_by_200ms_probe",!a,"probe before sending => NOT_SENT");
  printf("{\"id\":\"T3d\",\"IsHungAppWindow_during_2s_stall\":%d}\n",h2);
  for(int retry=0;retry<2;retry++){front();S->clicks=0;reset();S->hang=2000;waitv(&S->hanging,1,500);clk();int c=waitv(&S->clicks,1,500);if(!c&&retry)clk();waitv(&S->hanging,0,4000);Sleep(300);
    printf("{\"id\":\"T3e\",\"retry_on_unknown\":%d,\"confirmed_in_500ms\":%d,\"clicks_after_resume\":%ld}\n",retry,c,S->clicks);
    if(!retry)verdict("T3e_unknown_without_retry_lands_once",!c&&S->clicks==1,"late effect");else verdict("T3e_control_retry_duplicates",S->clicks==2,"shows why UNKNOWN must not be retried");}}
static void t3f(){front();S->hang=8000;waitv(&S->hanging,1,500);clk();Sleep(6500);int h8=IsHungAppWindow(HW(S->main_));waitv(&S->hanging,0,4000);Sleep(200);printf("{\"id\":\"T3f\",\"IsHungAppWindow_at_6.5s_of_8s_stall\":%d}\n",h8);}
static int nf,nd,nz;static int begin_drag(){int f=front();if(!f){nf++;return 0;}reset();S->drops=S->cancels=0;S->stray=0;S->lastret=0;POINT a=mid(S->src),b=mid(S->dst);mv(a.x,a.y,G(0));Sleep(30);btn(0,G(0));if(!waitv(&S->dragging,1,500)){nd++;return 0;}for(int i=1;i<=12;i++){mv(a.x+(b.x-a.x)*i/12,a.y,G(0));Sleep(10);}Sleep(40);if(!S->dragging)nz++;return f&&S->dragging;}
static int inmove(){GUITHREADINFO g={sizeof g};GetGUIThreadInfo(GetWindowThreadProcessId(HW(S->main_),0),&g);return (g.flags&GUI_INMOVESIZE)!=0;}
static void t4(int N){const char*nm[]={"esc_verify_release","release_first_then_esc","committed_no_esc","stall2s_esc_only","stall2s_esc_then_release_at_once","focus_lost_esc_unchecked"};
  for(int m=0;m<6;m++){int est=0,drops=0,canc=0,unk=0,late=0,wrong=0,stray=0,capa=0,fl=0;
    for(int k=0;k<N;k++){if(!begin_drag()){btn(1,G(1));Sleep(100);continue;}
      if(m==5){fdo(4,0,0);fwait();Sleep(80);if(GetForegroundWindow()!=HW(S->fwin)){btn(1,G(1));Sleep(100);fdo(5,0,0);fwait();continue;}fl++;}
      est++;int v=0; /*1 cancelled 2 committed 3 unknown*/
      if(m==3||m==4){POINT b=mid(S->dst);S->hang=2000;mv(b.x+1,b.y,G(0));btn(0,G(1));if(!waitv(&S->hanging,1,300)){key(VK_SHIFT,0,G(1));key(VK_SHIFT,1,G(1));waitv(&S->hanging,1,300);}if(!S->hanging){est--;S->hang=0;key(VK_ESCAPE,0,G(1));key(VK_ESCAPE,1,G(1));btn(1,G(1));Sleep(200);continue;}}
      if(m==1){btn(1,G(1));Sleep(60);key(VK_ESCAPE,0,G(1));key(VK_ESCAPE,1,G(1));}
      else if(m==2){btn(1,G(0));waitv(&S->dragging,0,500);v=S->drops?2:3;}
      else{key(VK_ESCAPE,0,G(1));key(VK_ESCAPE,1,G(1));if(m==4)btn(1,G(1));waitv(&S->dragging,0,500);v=(!S->dragging&&S->drops==0&&S->lastret==DRAGDROP_S_CANCEL)?1:3;}
      capa+=cap();if(m==3||m==4){waitv(&S->hanging,0,4000);waitv(&S->dragging,0,700);}
      if(v==3)unk++; int lc=(S->lastret==DRAGDROP_S_CANCEL&&!S->dragging);if(v==3&&lc)late++;
      btn(1,G(1));Sleep(120);drops+=S->drops;canc+=S->cancels;stray+=S->stray;if(v==1&&S->drops)wrong++;if(m==5){fdo(5,0,0);fwait();}
      if(S->dragging){key(VK_ESCAPE,0,G(1));key(VK_ESCAPE,1,G(1));Sleep(100);}}
    printf("{\"id\":\"T4\",\"case\":\"%s\",\"established\":%d,\"of\":%d,\"drops\":%d,\"cancels\":%d,\"verdict_unknown\":%d,\"unknown_later_cancelled\":%d,\"said_cancelled_but_dropped\":%d,\"stray_esc_in_other_window\":%d,\"capture_still_held\":%d}\n",nm[m],est,N,drops,canc,unk,late,wrong,stray,capa);
    if(m==0)verdict("T4a_esc_verify_release_never_drops",est<N*9/10?-1:drops==0&&canc==est&&!wrong,"");
    if(m==1)verdict("T4b_control_release_first_drops",est<N*9/10?-1:drops==est,"shows a plain button release is a drop");
    if(m==2)verdict("T4c_committed_drag_reported_committed",est<N*9/10?-1:drops==est&&!unk,"");
    if(m==3)verdict("T4d_stall_gives_UNKNOWN_not_CANCELLED",est<N*9/10?-1:unk==est&&!wrong,"");}
  printf("{\"id\":\"T4\",\"why_not_established\":{\"no_foreground\":%d,\"drag_never_started\":%d,\"drag_ended_early\":%d,\"last_hresult\":\"0x%08lx\"}}\n",nf,nd,nz,(unsigned long)S->lastret);
  /* window move loop */
  for(int esc=0;esc<2;esc++){int M=esc?100:30,wn=0,same=0,notyet=0,naive=0,naive_wrong=0,strict=0,strict_wrong=0,unk=0;
    for(int k=0;k<M;k++){if(!front())continue;reset();RECT r0,r1,r2;GetWindowRect(HW(S->main_),&r0);mv(r0.left+300,r0.top+12,G(0));Sleep(20);btn(0,G(0));Sleep(20);for(int i=1;i<=12;i++){mv(r0.left+300+i*5,r0.top+12,G(0));Sleep(10);}Sleep(60);
      int began=inmove();notyet+=!began;int nv=0,sv=0;
      if(esc){key(VK_ESCAPE,0,G(1));key(VK_ESCAPE,1,G(1));Sleep(100);GetWindowRect(HW(S->main_),&r1);nv=!inmove()&&r1.left==r0.left;sv=nv&&began;}
      btn(1,G(1));Sleep(150);GetWindowRect(HW(S->main_),&r2);wn++;int home=r2.left==r0.left;same+=home;naive+=nv;naive_wrong+=nv&&!home;strict+=sv;strict_wrong+=sv&&!home;unk+=esc&&!sv;
      if(!home){SetWindowPos(HW(S->main_),0,r0.left,r0.top,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);Sleep(30);}}
    printf("{\"id\":\"T4w\",\"case\":\"window_move_%s\",\"n\":%d,\"ended_at_origin\":%d,\"move_had_not_begun_when_stopped\":%d,\"end_state_check_only\":{\"said_cancelled\":%d,\"wrong\":%d},\"begin_and_end_check\":{\"said_cancelled\":%d,\"wrong\":%d,\"said_unknown\":%d}}\n",esc?"esc_then_release":"release_only",wn,same,notyet,naive,naive_wrong,strict,strict_wrong,unk);
    if(esc)verdict("T4w_begin_and_end_check_never_wrongly_says_cancelled",wn<M*9/10?-1:strict_wrong==0,"a window that has not started moving yet can look cancelled");else verdict("T4w_control_release_moves_window",wn<M*9/10?-1:same==0,"");}}
static void t5(int N){for(int m=0;m<2;m++){static double iv[4000],dev[4000];int n=0;HANDLE t=CreateWaitableTimerExA(0,0,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);front();reset();gate=0;
    for(int k=0;k<N;k++){LONGLONG t0=now(),prev=0;for(int i=0;i<12;i++){if(m==1&&i){LARGE_INTEGER d;LONGLONG left=t0+F.QuadPart*i/100-now();if(left>0){d.QuadPart=-(left*10000000/F.QuadPart);if(!d.QuadPart)d.QuadPart=-1;SetWaitableTimer(t,&d,0,0,0,0);WaitForSingleObject(t,INFINITE);}}else if(i)Sleep(10);
        mv(150+i*50,430,G(0));LONGLONG q=now();if(i){iv[n]=ms(q-prev);dev[n]=iv[n]>10?iv[n]-10:10-iv[n];n++;}prev=q;}Sleep(20);}
    qsort(iv,n,8,cmp);qsort(dev,n,8,cmp);printf("{\"id\":\"T5\",\"method\":\"%s\",\"timer_created\":%d,\"intervals\":%d,\"median_ms\":%.2f,\"p95_abs_dev_ms\":%.2f,\"max_interval_ms\":%.2f}\n",m?"high-resolution timer, absolute deadlines":"Sleep(10)",t!=0,n,iv[n/2],dev[(int)(n*.95)],iv[n-1]);gate=1;}}
static void t67(){front();reset();gate=0;key(VK_F16,0,G(0));Sleep(30);fdo(2,0,VK_F16);fwait();Sleep(30);int both=(GetAsyncKeyState(VK_F16)&0x8000)!=0;key(VK_F16,1,G(0));Sleep(30);int after=(GetAsyncKeyState(VK_F16)&0x8000)!=0;fdo(3,0,VK_F16);fwait();
  printf("{\"id\":\"T6\",\"down_while_both_hold\":%d,\"still_down_after_only_own_release\":%d}\n",both,after);verdict("T6_one_shared_state_per_key",both&&!after,"own release also releases the other source => ledger needed");
  LASTINPUTINFO li={sizeof li};int z=0;for(int i=0;i<50;i++){Sleep(23);key(VK_F13,0,G(0));GetLastInputInfo(&li);DWORD e=GetTickCount()-li.dwTime;z+=(e==0);key(VK_F13,1,G(0));}
  printf("{\"id\":\"T7a\",\"injected_input_resets_GetLastInputInfo_to_same_tick\":\"%d/50\"}\n",z);
  double w[20];DWORD dbl=GetDoubleClickTime();for(int i=0;i<20;i++){Sleep(600);S->fdelay=0;InterlockedExchange(&S->fcmd,0);fdo(6,150,0);Sleep(200+i*3);LONGLONG t0=now();for(;;){GetLastInputInfo(&li);int e=(int)(GetTickCount()-li.dwTime);if(!(0<e&&e<(int)dbl))break;Sleep(0);}w[i]=ms(now()-t0);fwait();}
  qsort(w,20,8,cmp);printf("{\"id\":\"T7b\",\"what\":\"pywinauto 0.6.8 pre-click loop with UFO wait=0 while another source keeps moving the mouse (Sleep(8) between moves)\",\"released_after_ms\":{\"min\":%.1f,\"median\":%.1f,\"max\":%.1f},\"source_moves\":150,\"double_click_ms\":%lu}\n",w[0],w[10],w[19],dbl);
  verdict("T7_loop_does_not_yield_to_an_active_second_source",w[19]<400,"PASS here means the defect is confirmed");gate=1;}
static void t8(int N){ShowWindow(HW(S->fwin),SW_SHOWNOACTIVATE);int truth=0,ev=0,poll=0,tight=0,lost=0;srand(11);
  for(int k=0;k<N;k++){if(!front()){lost++;continue;}Sleep(30);S->lostfg=0;fgev=0;int p=0,t=0;LONGLONG t0=now(),next=t0;fdo(7,rand()%1500,0);
    while(S->fcmd||ms(now()-t0)<60){HWND g=GetForegroundWindow();if(g!=HW(S->main_))t=1;if(now()>=next){if(g!=HW(S->main_))p=1;next+=F.QuadPart/100;}}
    Sleep(40);if(!S->lostfg){lost++;continue;}truth++;ev+=fgev>0;poll+=p;tight+=t;}
  printf("{\"id\":\"T8\",\"focus_left_and_came_back\":%d,\"not_established\":%d,\"seen_by_event_hook\":%d,\"seen_by_10ms_poll\":%d,\"seen_by_tight_poll\":%d}\n",truth,lost,ev,poll,tight);
  verdict("T8_focus_blip_never_missed_by_event_history",truth<N/2?-1:ev==truth,"a current-focus check alone is not enough");fdo(5,0,0);fwait();}
static void t9(){front();reset();gate=0;stall=2000;int noack=0;double mx=0;for(int i=0;i<15;i++){LONG b=seen_own;LONGLONG t=now();key(VK_F13,i&1,G(0));double d=ms(now()-t);if(d>mx)mx=d;if(seen_own==b)noack++;}
  stall=0;Sleep(3000);reset();for(int i=0;i<10;i++){key(VK_F13,i&1,G(0));}Sleep(100);LONG seen=seen_own;
  printf("{\"id\":\"T9\",\"events_sent_while_hook_stalled\":15,\"without_ack_on_return\":%d,\"longest_SendInput_ms\":%.0f,\"after_recovery_sent\":10,\"after_recovery_seen_by_hook\":%ld,\"hook_silently_removed\":%s}\n",noack,mx,seen,seen==0?"true":"false");
  verdict("T9_missing_ack_exposes_a_dead_or_late_hook",noack>0,"stop when one's own event is not echoed by the hook");
  int fo=front();reset();gate=1;epoch=5;LONG n0=S->nlog;for(int i=0;i<10;i++){key(VK_F13,0,TAG(0,1,i));key(VK_F13,1,TAG(1,5,i));}Sleep(100);LONG okh=S->nlog-n0;
  stall=1000;n0=S->nlog;for(int i=0;i<5;i++){key(VK_F13,0,TAG(0,1,i));key(VK_F13,1,TAG(1,5,i));}stall=0;Sleep(2500);LONG late=S->nlog-n0;
  printf("{\"id\":\"T9b\",\"stale_events_sent\":10,\"reached_target_with_healthy_hook\":%ld,\"stale_events_sent_with_late_hook\":5,\"reached_target_with_late_hook\":%ld}\n",okh,late);
  verdict("T9b_late_hook_lets_stale_events_through",!fo?-1:okh==0&&late>0,"PASS confirms the weakness: the hook must not be the only safeguard");
  PostThreadMessageA(hookthr,WM_QUIT,0,0);for(int i=0;i<400&&hooks;i++)Sleep(5);CreateThread(0,0,hth,0,0,0);for(int i=0;i<400&&!hooks;i++)Sleep(5);key(VK_F13,1,G(1));gate=1;}
int main(int c,char**v){sh_open();if(c>1&&!strcmp(v[1],"target"))return target();if(c>1&&!strcmp(v[1],"foreign"))return foreign();
  int N2=c>1?atoi(v[1]):300,N4=c>2?atoi(v[2]):30,N3=c>3?atoi(v[3]):N2;memset(S,0,sizeof *S);char me[MAX_PATH],cl[MAX_PATH+20];GetModuleFileNameA(0,me,MAX_PATH);STARTUPINFOA si={sizeof si};PROCESS_INFORMATION p1,p2;
  sprintf(cl,"\"%s\" target",me);CreateProcessA(0,cl,0,0,0,0,0,0,&si,&p1);sprintf(cl,"\"%s\" foreign",me);CreateProcessA(0,cl,0,0,0,0,0,0,&si,&p2);if(!waitv(&S->ready,1,15000)||!waitv(&S->fready,1,15000)){puts("{\"fatal\":\"windows not ready\"}");return 3;}
  CreateThread(0,0,hth,0,0,0);while(!hooks)Sleep(5);Sleep(300);
  OSVERSIONINFOW o={sizeof o};HMODULE nt=GetModuleHandleA("ntdll");((LONG(WINAPI*)(void*))GetProcAddress(nt,"RtlGetVersion"))(&o);const char*(*wv)(void)=(void*)GetProcAddress(nt,"wine_get_version");
  printf("{\"env\":{\"windows\":\"%lu.%lu.%lu\",\"wine\":\"%s\",\"screen\":\"%dx%d\",\"hooks\":%ld,\"foreground_ok\":%d,\"remote_session\":%d}}\n",o.dwMajorVersion,o.dwMinorVersion,o.dwBuildNumber,wv?wv():"no",GetSystemMetrics(0),GetSystemMetrics(1),hooks,front(),GetSystemMetrics(SM_REMOTESESSION));
  SystemParametersInfoA(SPI_SETFOREGROUNDLOCKTIMEOUT,0,0,0);
  if(!front()){who("foreground",GetForegroundWindow());POINT p=mid(S->btn);who("window_over_button",GetAncestor(WindowFromPoint(p),GA_ROOT));}
  t1();t2(N2,N3);t3();t4(N4);t5(15);t67();t8(60);t9();t3f();printf("{\"summary\":{\"pass\":%d,\"fail\":%d,\"not_established\":%d,\"slowest_hook_ms\":%.3f}}\n",pass,fail,nest,ms(hookmax));S->quit=1;WaitForSingleObject(p1.hProcess,2000);WaitForSingleObject(p2.hProcess,2000);TerminateProcess(p1.hProcess,0);TerminateProcess(p2.hProcess,0);return fail?1:nest?2:0;}
