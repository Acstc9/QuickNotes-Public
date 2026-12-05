#include "address.h"
API int GetWindowTextW(H,W*,int),DestroyWindow(H);
API H SetFocus(H);

static W macIP[64],configPath[1024];
static H editMac;
static int finished,accepted;

static int readMac(void) {
    H file=CreateFileW(configPath,0x80000000,1,0,3,0x80,0);
    if(file==(H)-1)return 0;
    char buf[32]; U n=0;
    int ok=ReadFile(file,buf,sizeof(buf),&n,0);
    CloseHandle(file);
    if(!ok||n==sizeof(buf))return 0;
    while(n&&(buf[n-1]=='\r'||buf[n-1]=='\n'))n--;
    for(U i=0;i<n;i++){
        if(!buf[i])return 0;
        macIP[i]=(unsigned char)buf[i];
    }
    macIP[n]=0;
    return validMac(macIP);
}

static void saveMac(H h) {
    char buf[16]; U written=0;
    int n=GetWindowTextW(editMac,macIP,64);
    if(!validMac(macIP)){
        MessageBoxW(h,L"Enter the Mac's Tailscale IPv4 address (100.x.y.z).",L"QuickNotes",48);
        SetFocus(editMac); return;
    }
    for(int i=0;i<n;i++)buf[i]=(char)macIP[i];
    H file=CreateFileW(configPath,0x40000000,0,0,2,0x80,0);
    int ok=0;
    if(file!=(H)-1){
        ok=WriteFile(file,buf,n,&written,0)&&written==(U)n;
        CloseHandle(file);
    }
    if(!ok){ MessageBoxW(h,L"Cannot save the address in LocalAppData.",L"QuickNotes",16); return; }
    accepted=finished=1;
}

static L setupProc(H h,U m,UP w,L l) {
    if(m==0x111 && (w&65535)==1){saveMac(h);return 0;}
    if(m==0x10){finished=1;return 0;}
    return DefWindowProcW(h,m,w,l);
}

static void setupMac(U base) {
    copy(configPath,path);
    copy(configPath+base,L"\\QuickNotes-Public-Mac.txt");
    int saved=readMac();
    if(saved && GetKeyState(16)>=0)return;
    if(!saved)macIP[0]=0;
    H inst=GetModuleHandleW(0);
    Class c={0,setupProc,0,0,inst,0,LoadCursorW(0,(W*)32512),(H)16,0,L"QuickNotesSetup"};
    if(!RegisterClassW(&c))fail(L"Cannot register setup window.");
    H h=CreateWindowExW(0,c.name,L"QuickNotes",0x00c80000,(int)0x80000000,0,380,195,0,0,inst,0);
    if(!h)fail(L"Cannot open setup.");
    H label=CreateWindowExW(0,L"STATIC",L"Mac Tailscale IPv4 (100.x.y.z)",0x50000000,16,15,324,25,h,0,inst,0);
    editMac=CreateWindowExW(0x200,L"EDIT",macIP,0x50010080,16,44,324,28,h,0,inst,0);
    H save=CreateWindowExW(0,L"BUTTON",L"Save",0x50010001,240,87,100,31,h,(H)1,inst,0);
    if(!label||!editMac||!save)fail(L"Cannot create address controls.");
    ShowWindow(h,5);SetForegroundWindow(h);SetFocus(editMac);
    Msg msg;
    while(!finished && GetMessageW(&msg,0,0,0)>0){
        if(msg.msg==0x100 && msg.wp==13){saveMac(h);continue;}
        if(msg.msg==0x100 && msg.wp==27)break;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    DestroyWindow(h);
    if(!accepted)ExitProcess(0);
}
