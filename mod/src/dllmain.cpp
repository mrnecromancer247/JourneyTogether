#include "local_steam.h"
#include "party.h"
#include "multi.h"
#include "menu.h"
#include <stdio.h>
#include <stdarg.h>
#include <share.h>
#include <shlobj.h>
#include <string.h>
// Forward the real controller library.
#define FWD(n) __pragma(comment(linker,"/export:" #n "=libScePad_orig." #n))
FWD(scePadClose) FWD(scePadGetControllerInformation) FWD(scePadGetHandle) FWD(scePadGetJackState) FWD(scePadGetParticularMode)
FWD(scePadInit) FWD(scePadIsSupportedAudioFunction) FWD(scePadOpen) FWD(scePadRead) FWD(scePadReadState) FWD(scePadResetLightBar)
FWD(scePadResetOrientation) FWD(scePadSetAngularVelocityDeadbandState) FWD(scePadSetAudioOutPath) FWD(scePadSetLightBar)
FWD(scePadSetMotionSensorState) FWD(scePadSetParticularMode) FWD(scePadSetTiltCorrectionState) FWD(scePadSetVibration) FWD(scePadSetVolumeGain)

bool InstallConsole(const char* dir,int inst);
static FILE* g_log; static CRITICAL_SECTION g_cs; static int g_inst; static char g_save[MAX_PATH];
static void VLog(const char* fmt, va_list a){
    if(!g_log) return; char b[2048]; int n=_vsnprintf_s(b,_TRUNCATE,fmt,a); if(n<0) n=(int)strlen(b);
    while(n&&(b[n-1]=='\n'||b[n-1]=='\r')) b[--n]=0;
    EnterCriticalSection(&g_cs); SYSTEMTIME t; GetLocalTime(&t); fprintf(g_log,"%02d:%02d:%02d.%03d %s\n",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,b); fflush(g_log); LeaveCriticalSection(&g_cs); }
void Log(const char* fmt, ...){ va_list a; va_start(a,fmt); VLog(fmt,a); va_end(a); }
// The game's own "format into a shared ring and return the string" helper. Its result is used, so keep that contract.
static char g_ring[0x400000]; static volatile LONG64 g_ringPos;
static const char* GameLog(const char* fmt, ...){
    static thread_local char b[0x10000]; va_list a; va_start(a,fmt); int n=_vsnprintf_s(b,_TRUNCATE,fmt,a); va_end(a); if(n<0) n=(int)strlen(b);
    size_t at; do at=(size_t)(InterlockedExchangeAdd64(&g_ringPos,n+1)&(sizeof g_ring-1)); while(at+n+1>sizeof g_ring);
    memcpy(g_ring+at,b,n+1); if(strstr(b,"::")||strstr(b,"ERROR")||strstr(b,"Matchm")||strstr(b,"Connection")) Log("%s",b); return g_ring+at; }

static void* (*rContextInit)(void*); static void (*rRegCb)(void*,int); static void (*rUnregCb)(void*);
static void (*rRegRes)(void*,uint64_t); static void (*rUnregRes)(void*,uint64_t); static void (*rRun)();
static HANDLE (WINAPI *rMutex)(LPSECURITY_ATTRIBUTES,BOOL,LPCSTR); static BOOL (WINAPI *rFolder)(HWND,LPSTR,int,BOOL);

// Raw registration: local test transport first (test copies only), then Steam.
static void regCb(void* c,int id){ if(!g_inst||!local::RegisterCallback(c,id)) rRegCb(c,id); }
static void unregCb(void* c){ if(!g_inst||!local::UnregisterCallback(c)) rUnregCb(c); }
static void regRes(void* c,uint64_t h){ if(!g_inst||!local::RegisterCallResult(c,h)) rRegRes(c,h); }
static void unregRes(void* c,uint64_t h){ if(!g_inst||!local::UnregisterCallResult(c,h)) rUnregRes(c,h); }
static void *g_friends, *g_names, *g_utils; static char g_dir[MAX_PATH];
// The mod has a save of its own: JourneyTogether\saves\SAVE.BIN next to Journey.exe. The game keeps SAVE.BIN in the Steam cloud
// (ISteamRemoteStorage: 0 FileWrite, 1 FileRead, 6 FileDelete, 13 FileExists, 15 GetFileSize), or, when the cloud is off, in
// AppData\Local through fopen (its only user of that name is 0x139ac0). Both ways lead to the own save. It begins as a copy of the player's
// own save; after that the own save is neither read nor written while the mod is installed.
struct Cloud { void** vt; void* real; }; static Cloud* g_store; static char g_own[MAX_PATH];
static bool IsSave(const char* n){ return n&&!_stricmp(n,"SAVE.BIN"); }
static int OwnRead(void* d,int cap){ FILE* f=_fsopen(g_own,"rb",_SH_DENYNO); if(!f) return 0; int n=(int)fread(d,1,cap,f); fclose(f); return n; }
static bool OwnWrite(const void* d,int n){ char t[MAX_PATH]; sprintf_s(t,"%s.new",g_own); FILE* f=_fsopen(t,"wb",_SH_DENYRW); bool ok=f&&fwrite(d,1,n,f)==(size_t)n; if(f&&fclose(f)) ok=false;
    ok=ok&&MoveFileExA(t,g_own,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH); Log("[save] own save %s",ok?"written":"could NOT be written"); return ok; }
static int OwnSize(){ WIN32_FILE_ATTRIBUTE_DATA a; return GetFileAttributesExA(g_own,GetFileExInfoStandard,&a)?(int)a.nFileSizeLow:0; }
template<class R,class... A> static R Real(int slot,A... a){ return ((R(*)(void*,A...))(*(void***)g_store->real)[slot])(g_store->real,a...); }
static bool cWrite(Cloud*,const char* n,const void* d,int k){ return IsSave(n)?OwnWrite(d,k):Real<bool>(0,n,d,k); }
static int cRead(Cloud*,const char* n,void* d,int k){ return IsSave(n)?OwnRead(d,k):Real<int>(1,n,d,k); }
static bool cDelete(Cloud*,const char* n){ return IsSave(n)?DeleteFileA(g_own)!=0:Real<bool>(6,n); }
static bool cExists(Cloud*,const char* n){ return IsSave(n)?OwnSize()>0:Real<bool>(13,n); }
static int cSize(Cloud*,const char* n){ return IsSave(n)?OwnSize():Real<int>(15,n); }
// Test copies never see the real cloud: theirs is the SAVE.BIN in their folder, and a write to it would be a fault.
static FILE* TestMain(){ char f[MAX_PATH]; sprintf_s(f,"%s\\Annapurna Interactive\\Journey\\Steam\\SAVE.BIN",g_save); return _fsopen(f,"rb",_SH_DENYNO); }
static bool tWrite(void*,const char* n,const void*,int){ Log("[save] FAULT: write to the player's own save (%s)",n); return false; }
static int tRead(void*,const char*,void* d,int k){ FILE* f=TestMain(); if(!f) return 0; int n=(int)fread(d,1,k,f); fclose(f); return n; }
static bool tExists(void*,const char*){ FILE* f=TestMain(); if(f) fclose(f); return f!=0; }
static int tSize(void*,const char*){ static BYTE b[0x10000]; return tRead(0,0,b,sizeof b); }
static long long tNone(void*){ return 0; }
static void* OwnStore(void* real){
    if(g_store) return g_store; if(!real) return 0; void** v; g_store=(Cloud*)WrapInterface(real,64,&v); v[0]=(void*)cWrite; v[1]=(void*)cRead; v[6]=(void*)cDelete; v[13]=(void*)cExists; v[15]=(void*)cSize;
    if(OwnSize()>0){ Log("[save] own save in use"); return g_store; }
    static BYTE b[0x10000]; int n=Real<bool>(13,"SAVE.BIN")?Real<int>(15,"SAVE.BIN"):0; if(n<=0||n>(int)sizeof b){ Log("[save] no save to begin from"); return g_store; }
    if(Real<int>(1,"SAVE.BIN",(void*)b,n)==n&&OwnWrite(b,n)) Log("[save] own save begins as a copy of the player's save"); return g_store; }
static bool OwnFolder(){ // before the game can ask for its save
    char* n; GetModuleFileNameA(0,g_own,sizeof g_own); n=strrchr(g_own,'\\'); if(!n) return false; strcpy_s(n+1,sizeof g_own-(n+1-g_own),"JourneyTogether");
    CreateDirectoryA(g_own,0); strcat_s(g_own,"\\saves"); CreateDirectoryA(g_own,0); DWORD a=GetFileAttributesA(g_own); char t[MAX_PATH]; sprintf_s(t,"%s\\write%d.tmp",g_own,g_inst); FILE* f=_fsopen(t,"wb",_SH_DENYNO); if(f){ fclose(f); DeleteFileA(t); }
    size_t k=strlen(g_own); if(g_inst) sprintf_s(g_own+k,sizeof g_own-k,"\\SAVE%d.BIN",g_inst); else strcpy_s(g_own+k,sizeof g_own-k,"\\SAVE.BIN");
    return f&&a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY); }
static FILE* (*rFopen)(const char*,const char*);
static FILE* hFopen(const char* n,const char* mode){
    static const char end[]="\\Annapurna Interactive\\Journey\\Steam\\SAVE.BIN"; size_t k=n?strlen(n):0, e=sizeof end-1;
    if(k<e||_stricmp(n+k-e,end)) return rFopen(n,mode);
    if(mode&&mode[0]=='r'&&!strchr(mode,'+')&&OwnSize()<=0){ // no cloud save to begin from: the local one
        static BYTE b[0x10000]; FILE* f=rFopen(n,"rb"); int got=f?(int)fread(b,1,sizeof b,f):0; if(f) fclose(f); if(got>0&&got<(int)sizeof b&&OwnWrite(b,got)) Log("[save] own save begins as a copy of the player's local save"); }
    Log("[save] own save opened, cloud off (%s)",mode?mode:""); return rFopen(g_own,mode); }
static bool tOn(void*){ return true; }
static bool tQuota(void*,uint64_t* total,uint64_t* left){ *total=*left=1<<30; return true; }
static void* TestCloud(){ static void* vt[64]; static void** self=vt; for(auto& x:vt) x=(void*)tNone; vt[0]=(void*)tWrite; vt[1]=(void*)tRead; vt[13]=(void*)tExists; vt[15]=(void*)tSize; if(g_inst&1){ vt[20]=(void*)tQuota; vt[21]=(void*)tOn; vt[22]=(void*)tOn; } /* cloud on in copies 1 and 3, off in 2 and 4 */ return &self; }
static const char* NameOf(uint64_t id){ if(!g_names) return ""; void** v=*(void***)g_names; return id==party::Self()?((const char*(*)(void*))v[0])(g_names):((const char*(*)(void*,uint64_t))v[7])(g_names,id); }
static void OverlayInvite(uint64_t lobby){
    auto f=(void(*)(void*,uint64_t))GetProcAddress(GetModuleHandleA("steam_api64.dll"),"SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialog");
    auto on=(bool(*)(void*))GetProcAddress(GetModuleHandleA("steam_api64.dll"),"SteamAPI_ISteamUtils_IsOverlayEnabled");
    if(on&&g_utils&&!on(g_utils)){ Log("[party] Steam overlay is off"); party::Say("Turn on the Steam overlay to invite friends"); return; }
    Log("[party] opening invite window for %llx",lobby); if(f) f(g_friends,lobby); }

static void* hContextInit(void* p){
    void** c=(void**)rContextInit(p); if(!c||!c[1]||!c[2]||!c[4]||!c[8]) return c;
    if(!party::Ready()||c[4]!=party::Matchmaking()){ // fields follow CSteamAPIContext of this SDK
        g_friends=c[2]; g_utils=c[3];
        if(g_inst){ c[1]=local::WrapUser(c[1]); c[2]=local::WrapFriends(c[2]); c[4]=local::Matchmaking(); c[5]=local::WrapStats(c[5]); c[8]=local::Networking(); c[9]=TestCloud(); }
        c[9]=OwnStore(c[9]); g_names=c[2];
        party::Init({c[4],c[8],c[1],regCb,unregCb,regRes,unregRes,g_inst?local::Invite:OverlayInvite});
        c[4]=party::Matchmaking(); c[8]=party::Networking();
        multi::NameOf=NameOf; Log("[mod] Steam interfaces replaced"); }
    return c; }
static void hRegCb(void* c,int id){ if(party::Ready()) party::RegisterCallback(c,id); else { Log("[mod] early callback %d",id); regCb(c,id); } }
static void hUnregCb(void* c){ if(party::Ready()) party::UnregisterCallback(c); else unregCb(c); }
static void hRegRes(void* c,uint64_t h){ if(party::Ready()) party::RegisterCallResult(c,h); else regRes(c,h); }
static void hUnregRes(void* c,uint64_t h){ if(party::Ready()) party::UnregisterCallResult(c,h); else unregRes(c,h); }

// Without the menu (menu.cpp, F1): F2 invites, F3 leaves; the state is shown in the window title.
static HWND g_wnd; static BOOL CALLBACK FindWnd(HWND h,LPARAM){ DWORD p; GetWindowThreadProcessId(h,&p); if(p!=GetCurrentProcessId()||!IsWindowVisible(h)||GetWindow(h,GW_OWNER)) return TRUE; g_wnd=h; return FALSE; }
static bool Pressed(int key,bool& was){ bool d=(GetAsyncKeyState(key)&0x8000)!=0, hit=d&&!was; was=d; return hit; }
static void Keys(){
    if(!IsWindow(g_wnd)){ g_wnd=0; EnumWindows(FindWnd,0); if(!g_wnd) return; }
    static bool f2,f3; bool a=Pressed(VK_F2,f2), b=Pressed(VK_F3,f3);
    if(GetForegroundWindow()==g_wnd){ if(a) party::Invite(); if(b) party::Leave(); }
    static const wchar_t* shown=L""; const wchar_t* s=party::Status(); if(s!=shown&&wcscmp(s,shown)){ shown=s; wchar_t t[128]; swprintf_s(t,L"Journey%s",s); SetWindowTextW(g_wnd,t); } }
static void hRun(){ rRun(); if(g_inst) local::Pump(); party::Pump(); Keys(); menu::Update(NameOf); }
static HANDLE WINAPI hMutex(LPSECURITY_ATTRIBUTES s,BOOL o,LPCSTR n){
    char b[64]; if(n&&!strcmp(n,"Local\\Journey")){ sprintf_s(b,"Local\\Journey.test%d",g_inst); n=b; } return rMutex(s,o,n); }
static BOOL WINAPI hFolder(HWND h,LPSTR out,int id,BOOL create){
    int f=id&0xff; Log("[mod] folder request 0x%x",id);
    if(f==CSIDL_LOCAL_APPDATA||f==CSIDL_APPDATA||f==CSIDL_PERSONAL){ strcpy_s(out,MAX_PATH,g_save); return TRUE; }
    return rFolder(h,out,id,create); }

// Virtual gamepad per copy, driven by mod\tests\pad.py through shared memory.
struct Pad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
struct PadState { DWORD packet; Pad pad; };
static Pad* g_pads; static DWORD (WINAPI *rPad)(DWORD,PadState*);
static DWORD WINAPI hPad(DWORD user,PadState* s){
    if(user||!g_pads) return ERROR_DEVICE_NOT_CONNECTED;
    static DWORD n; static Pad last; Pad p=g_pads[g_inst-1]; if(memcmp(&p,&last,sizeof p)){ last=p; n++; } s->packet=n; s->pad=p; return 0; }

// The game asks for per-monitor DPI but ignores the change, so its picture shifts on a monitor with another scale.
// System DPI awareness lets Windows scale the window correctly instead.
static FARPROC (WINAPI *rProc)(HMODULE,LPCSTR); static long (WINAPI *rDpi)(int);
static long WINAPI hDpi(int){ return rDpi(1); }
static FARPROC WINAPI hProc(HMODULE m,LPCSTR n){ FARPROC f=rProc(m,n);
    if(f&&(ULONG_PTR)n>0xffff&&!strcmp(n,"SetProcessDpiAwareness")){ rDpi=(long(WINAPI*)(int))f; return (FARPROC)hDpi; } return f; }

static bool Patch(const char* dll,const char* name,void* hook,void** real){
    BYTE* b=(BYTE*)GetModuleHandleA(0); auto nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);
    auto d=(IMAGE_IMPORT_DESCRIPTOR*)(b+nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for(;d->Name;d++) if(!_stricmp((char*)b+d->Name,dll)&&d->OriginalFirstThunk){
        auto o=(IMAGE_THUNK_DATA*)(b+d->OriginalFirstThunk); auto f=(IMAGE_THUNK_DATA*)(b+d->FirstThunk);
        for(;o->u1.AddressOfData;o++,f++) if(!IMAGE_SNAP_BY_ORDINAL(o->u1.Ordinal)&&!strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b+o->u1.AddressOfData))->Name,name)){
            DWORD p; VirtualProtect(f,8,PAGE_READWRITE,&p); *real=(void*)f->u1.Function; f->u1.Function=(ULONGLONG)hook; VirtualProtect(f,8,p,&p); return true; } }
    Log("[mod] import not found: %s",name); return false; }

static void HookLog(){
    BYTE* p=(BYTE*)GetModuleHandleA(0)+0x2e3090; const BYTE want[]={0x48,0x89,0x4C,0x24,0x08,0x48,0x89,0x54,0x24,0x10};
    if(memcmp(p,want,sizeof want)){ Log("[mod] game log function not recognised"); return; }
    DWORD o; VirtualProtect(p,16,PAGE_EXECUTE_READWRITE,&o); BYTE j[14]={0xFF,0x25,0,0,0,0}; void* t=(void*)GameLog; memcpy(j+6,&t,8); memcpy(p,j,14);
    VirtualProtect(p,16,o,&o); FlushInstructionCache(GetCurrentProcess(),p,16); }

// Started from Steam the game stays the ordinary Journey. The mod wakes up when the launcher asks for it (it keeps touching JourneyTogether\start until the game runs)
// or when Steam starts the game because a friend's invite was accepted.
static bool Wanted(const char* dir){
    if(strstr(GetCommandLineA(),"+connect_lobby")) return true; char f[MAX_PATH]; sprintf_s(f,"%s\\JourneyTogether\\start",dir); WIN32_FILE_ATTRIBUTE_DATA a; if(!GetFileAttributesExA(f,GetFileExInfoStandard,&a)) return false;
    FILETIME n; GetSystemTimeAsFileTime(&n); ULARGE_INTEGER x={n.dwLowDateTime,n.dwHighDateTime},y={a.ftLastWriteTime.dwLowDateTime,a.ftLastWriteTime.dwHighDateTime}; long long age=(long long)(x.QuadPart-y.QuadPart)/10000000; return age>-60&&age<60; }
// One log for all starts, each begins with a line of its own; the launcher writes into it too. Past 20 MB it becomes JourneyTogether.old.log and a new one begins.
static void OpenLog(const char* dir){
    char d[MAX_PATH],f[MAX_PATH],old[MAX_PATH],v[32]="?"; sprintf_s(d,"%s\\JourneyTogether",dir); CreateDirectoryA(d,0); sprintf_s(f,"%s\\version.txt",d); if(FILE* q=_fsopen(f,"r",_SH_DENYNO)){ if(fscanf_s(q,"%31s",v,(unsigned)sizeof v)!=1) strcpy_s(v,"?"); fclose(q); }
    strcat_s(d,"\\logs"); CreateDirectoryA(d,0); sprintf_s(f,"%s\\JourneyTogether.log",d); sprintf_s(old,"%s\\JourneyTogether.old.log",d);
    WIN32_FILE_ATTRIBUTE_DATA a; if(GetFileAttributesExA(f,GetFileExInfoStandard,&a)&&(a.nFileSizeHigh||a.nFileSizeLow>20u<<20)) MoveFileExA(f,old,MOVEFILE_REPLACE_EXISTING);
    g_log=_fsopen(f,"a",_SH_DENYNO); if(!g_log) return; SYSTEMTIME t; GetLocalTime(&t); fprintf(g_log,"\n======== %04d-%02d-%02d %02d:%02d:%02d  the game starts, JourneyTogether %s ========\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,v); fflush(g_log); }
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,void*){
    if(why!=DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h); InitializeCriticalSection(&g_cs);
    char v[16]=""; GetEnvironmentVariableA("JT_INSTANCE",v,sizeof v); g_inst=atoi(v);
    char log[MAX_PATH]="",dir[MAX_PATH]="";
    if(g_inst<1||g_inst>4){ // normal play through Steam: only the real game, never the test folder
        g_inst=0; char exe[MAX_PATH]=""; GetModuleFileNameA(0,exe,sizeof exe); char* n=strrchr(exe,'\\'); if(!n||_stricmp(n+1,"Journey.exe")) return TRUE;
        strcpy_s(dir,exe); *strrchr(dir,'\\')=0; sprintf_s(log,"%s\\JT_TEST_ONLY",dir); if(GetFileAttributesA(log)!=INVALID_FILE_ATTRIBUTES||!Wanted(dir)) return TRUE;
        OpenLog(dir);
    } else {
        GetEnvironmentVariableA("JT_DIR",dir,sizeof dir); sprintf_s(log,"%s\\journey%d.log",dir,g_inst); sprintf_s(g_save,"%s\\save%d",dir,g_inst);
        g_log=_fsopen(log,"w",_SH_DENYNO);
        if(!g_log||GetFileAttributesA(g_save)==INVALID_FILE_ATTRIBUTES){ MessageBoxA(0,"JT_DIR is wrong; use mod\\tests\\run.ps1","JourneyTogether",0); return FALSE; }
        if(!local::Init(g_inst)) { MessageBoxA(0,"Local test mode failed to start","JourneyTogether",0); return FALSE; } }
    strcpy_s(g_dir,dir); const char* st="steam_api64.dll"; bool ok=true;
    ok&=Patch(st,"SteamInternal_ContextInit",hContextInit,(void**)&rContextInit);
    ok&=Patch(st,"SteamAPI_RegisterCallback",hRegCb,(void**)&rRegCb); ok&=Patch(st,"SteamAPI_UnregisterCallback",hUnregCb,(void**)&rUnregCb);
    ok&=Patch(st,"SteamAPI_RegisterCallResult",hRegRes,(void**)&rRegRes); ok&=Patch(st,"SteamAPI_UnregisterCallResult",hUnregRes,(void**)&rUnregRes);
    ok&=Patch(st,"SteamAPI_RunCallbacks",hRun,(void**)&rRun);
    ok&=Patch("api-ms-win-crt-stdio-l1-1-0.dll","fopen",hFopen,(void**)&rFopen);
    if(ok&&!OwnFolder()){ MessageBoxA(0,"The folder JourneyTogether\\saves next to Journey.exe cannot be written to.\nThe mod keeps its own save there.","JourneyTogether",0); return FALSE; }
    if(g_inst){
    ok&=Patch("KERNEL32.dll","CreateMutexA",hMutex,(void**)&rMutex); ok&=Patch("SHELL32.dll","SHGetSpecialFolderPathA",hFolder,(void**)&rFolder);
    ok&=Patch("KERNEL32.dll","GetProcAddress",hProc,(void**)&rProc);
    ok&=Patch("XINPUT9_1_0.dll","XInputGetState",hPad,(void**)&rPad);
    HANDLE pm=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(Pad)*4,"Local\\JourneyTogether.pad"); if(pm) g_pads=(Pad*)MapViewOfFile(pm,FILE_MAP_ALL_ACCESS,0,0,0); }
    char nm[4]=""; GetEnvironmentVariableA("JT_NOMENU",nm,4);
    if(g_inst&&nm[0]) Log("[menu] off for this test"); else if(ok&&!menu::Install(Patch)) Log("[menu] unavailable");
    if(!ok){ MessageBoxA(0,"Unsupported Journey.exe","JourneyTogether",0); return FALSE; } // never fall back to real saves
    char gd[4]=""; GetEnvironmentVariableA("JT_GUARD",gd,4); if(g_inst&&gd[0]) multi::GuardHeap();
    multi::WatchCrashes();
#ifndef JT_TWO
    char no[4]=""; GetEnvironmentVariableA("JT_NOMULTI",no,4); if(g_inst&&no[0]) Log("[multi] off for this test"); else if(!multi::Install()){ Log("[multi] unavailable"); MessageBoxA(0,"This version of Journey.exe is not supported by the four-player mod.\nStart the game from Steam to play without it.","JourneyTogether",0); return FALSE; } // half installed is worse than not at all
#endif
    if(g_inst) HookLog(); if(!InstallConsole(dir,g_inst)) Log("[mod] console unavailable"); Log("[mod] loaded, copy %d",g_inst); return TRUE; }
