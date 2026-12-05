/* Windows x64, synchronous WinHTTP. No proxy or redirects. */
API H WinHttpOpen(const W*,U,const W*,const W*,U);
API int WinHttpSetTimeouts(H,int,int,int,int);
API H WinHttpConnect(H,const W*,unsigned short,U);
API H WinHttpOpenRequest(H,const W*,const W*,const W*,const W*,const W**,U);
API int WinHttpSetOption(H,U,void*,U);
API int WinHttpSendRequest(H,const W*,U,void*,U,U,UP);
API int WinHttpReceiveResponse(H,void*);
API int WinHttpQueryHeaders(H,U,const W*,void*,U*,U*);
API int WinHttpReadData(H,void*,U,U*);
API int WinHttpCloseHandle(H);

#define NOTE_BYTES 1048576
static W incoming[NOTE_BYTES+1];
static volatile int pendingNote;
static char wireNote[NOTE_BYTES+1];
static W conditional[192];

static int fetchNote(H request) {
    U never=0, status=0, size=sizeof(status);
    /* WINHTTP_OPTION_REDIRECT_POLICY / WINHTTP_OPTION_REDIRECT_POLICY_NEVER */
    if (!WinHttpSetOption(request,88,&never,sizeof(never))) return 0;
    if (!WinHttpSendRequest(request,conditional[0]?conditional:0,
                            conditional[0]?(U)-1:0,0,0,0,0) ||
        !WinHttpReceiveResponse(request,0) ||
        !WinHttpQueryHeaders(request,19|0x20000000,0,&status,&size,0)) return 0;
    if (status==304) return conditional[0]!=0;
    if (status!=200) return 0;

    U expected=0, used=0;
    size=sizeof(expected);
    /* The paired server always supplies Content-Length, including for empty notes. */
    if (!WinHttpQueryHeaders(request,5|0x20000000,0,&expected,&size,0) ||
        expected>NOTE_BYTES) return 0;
    while (used<expected) {
        U got=0, n=expected-used;
        if (!WinHttpReadData(request,wireNote+used,n>16384?16384:n,&got) ||
            got==0 || got>n) return 0;
        used+=got;
    }
    U start=(used>=3 && (unsigned char)wireNote[0]==239 &&
             (unsigned char)wireNote[1]==187 && (unsigned char)wireNote[2]==191)?3:0;
    for (U i=start;i<used;i++) if (!wireNote[i]) return 0;
    while (__atomic_load_n(&pendingNote,__ATOMIC_ACQUIRE)) Sleep(25);
    int count=0;
    if (used>start) {
        count=MultiByteToWideChar(65001,8,wireNote+start,(int)(used-start),incoming,NOTE_BYTES);
        if (!count) return 0;
    }
    incoming[count]=0;
    __atomic_store_n(&pendingNote,1,__ATOMIC_RELEASE);
    if (!PostMessageW(win,0x8101,0,0)) {
        __atomic_store_n(&pendingNote,0,__ATOMIC_RELEASE);
        return 0;
    }

    /* Only acknowledge a revision after the UI message has been queued.
       Restrict echoed header data to visible ASCII, with no CR/LF. */
    W tag[160];
    size=sizeof(tag);
    conditional[0]=0;
    if (WinHttpQueryHeaders(request,65535,L"ETag",tag,&size,0) &&
        size>0 && size<sizeof(tag) && !(size&1)) {
        const W *prefix=L"If-None-Match: ";
        U n=0;
        for (U i=0;i<size/2;i++) if (tag[i]<33 || tag[i]>126) return 1;
        while (*prefix) conditional[n++]=*prefix++;
        for (U i=0;i<size/2;i++) conditional[n++]=tag[i];
        conditional[n++]=13; conditional[n++]=10; conditional[n]=0;
    }
    return 1;
}

static U pollWorker(void *unused) {
    (void)unused;
    H session=0, connection=0;
    for (;;) {
        if (!session) {
            session=WinHttpOpen(L"QuickNotes",1,0,0,0); /* NO_PROXY */
            if (session && !WinHttpSetTimeouts(session,3000,3000,4000,4000)) {
                WinHttpCloseHandle(session); session=0;
            }
        }
        if (session && !connection) connection=WinHttpConnect(session,macIP,47831,0);
        H request=connection?WinHttpOpenRequest(connection,L"GET",L"/note",0,0,0,0):0;
        int online=request && fetchNote(request);
        if (request) WinHttpCloseHandle(request);
        if (!online && connection) { WinHttpCloseHandle(connection); connection=0; }
        PostMessageW(win,0x8102,(UP)online,0);
        Sleep(2000);
    }
    return 0;
}
