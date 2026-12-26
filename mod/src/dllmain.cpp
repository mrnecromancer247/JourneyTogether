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
static void *g_friends, *g_names, *g_utils;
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
        if(g_inst){ c[1]=local::WrapUser(c[1]); c[2]=local::WrapFriends(c[2]); c[4]=local::Matchmaking(); c[5]=local::WrapStats(c[5]); c[8]=local::Networking(); c[9]=0; } // no cloud saves
        g_names=c[2];
        party::Init({c[4],c[8],c[1],regCb,unregCb,regRes,unregRes,g_inst?local::Invite:OverlayInvite});
        c[4]=party::Matchmaking(); c[8]=party::Networking();
        Log("[mod] Steam interfaces replaced"); }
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

// Virtual gamepad per copy, driven by mod\pad.py through shared memory.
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

BOOL WINAPI DllMain(HINSTANCE h,DWORD why,void*){
    if(why!=DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h); InitializeCriticalSection(&g_cs);
    char v[16]=""; GetEnvironmentVariableA("JT_INSTANCE",v,sizeof v); g_inst=atoi(v);
    char log[MAX_PATH]="",dir[MAX_PATH]="";
    if(g_inst<1||g_inst>4){ // normal play through Steam: only the real game, never the test folder
        g_inst=0; char exe[MAX_PATH]=""; GetModuleFileNameA(0,exe,sizeof exe); char* n=strrchr(exe,'\\'); if(!n||_stricmp(n+1,"Journey.exe")) return TRUE;
        strcpy_s(dir,exe); *strrchr(dir,'\\')=0; sprintf_s(log,"%s\\JT_TEST_ONLY",dir); if(GetFileAttributesA(log)!=INVALID_FILE_ATTRIBUTES) return TRUE;
        sprintf_s(log,"%s\\JourneyTogether.log",dir); g_log=_fsopen(log,"w",_SH_DENYNO);
    } else {
        GetEnvironmentVariableA("JT_DIR",dir,sizeof dir); sprintf_s(log,"%s\\journey%d.log",dir,g_inst); sprintf_s(g_save,"%s\\save%d",dir,g_inst);
        g_log=_fsopen(log,"w",_SH_DENYNO);
        if(!g_log||GetFileAttributesA(g_save)==INVALID_FILE_ATTRIBUTES){ MessageBoxA(0,"JT_DIR is wrong; use mod\\run.ps1","JourneyTogether",0); return FALSE; }
        if(!local::Init(g_inst)) { MessageBoxA(0,"Local test mode failed to start","JourneyTogether",0); return FALSE; } }
    const char* st="steam_api64.dll"; bool ok=true;
    ok&=Patch(st,"SteamInternal_ContextInit",hContextInit,(void**)&rContextInit);
    ok&=Patch(st,"SteamAPI_RegisterCallback",hRegCb,(void**)&rRegCb); ok&=Patch(st,"SteamAPI_UnregisterCallback",hUnregCb,(void**)&rUnregCb);
    ok&=Patch(st,"SteamAPI_RegisterCallResult",hRegRes,(void**)&rRegRes); ok&=Patch(st,"SteamAPI_UnregisterCallResult",hUnregRes,(void**)&rUnregRes);
    ok&=Patch(st,"SteamAPI_RunCallbacks",hRun,(void**)&rRun);
    if(g_inst){
    ok&=Patch("KERNEL32.dll","CreateMutexA",hMutex,(void**)&rMutex); ok&=Patch("SHELL32.dll","SHGetSpecialFolderPathA",hFolder,(void**)&rFolder);
    ok&=Patch("KERNEL32.dll","GetProcAddress",hProc,(void**)&rProc);
    ok&=Patch("XINPUT9_1_0.dll","XInputGetState",hPad,(void**)&rPad);
    HANDLE pm=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(Pad)*4,"Local\\JourneyTogether.pad"); if(pm) g_pads=(Pad*)MapViewOfFile(pm,FILE_MAP_ALL_ACCESS,0,0,0); }
    char nm[4]=""; GetEnvironmentVariableA("JT_NOMENU",nm,4);
    if(g_inst&&nm[0]) Log("[menu] off for this test"); else if(ok&&!menu::Install(Patch)) Log("[menu] unavailable");
    if(!ok){ MessageBoxA(0,"Unsupported Journey.exe","JourneyTogether",0); return FALSE; } // never fall back to real saves
    char gd[4]=""; GetEnvironmentVariableA("JT_GUARD",gd,4); if(g_inst&&gd[0]) multi::GuardHeap();
    if(g_inst) multi::WatchCrashes();
#ifndef JT_TWO
    char no[4]=""; GetEnvironmentVariableA("JT_NOMULTI",no,4); if(g_inst&&no[0]) Log("[multi] off for this test"); else if(!multi::Install()) Log("[multi] unavailable");
#endif
    if(g_inst) HookLog(); if(!InstallConsole(dir,g_inst)) Log("[mod] console unavailable"); Log("[mod] loaded, copy %d",g_inst); return TRUE; }
