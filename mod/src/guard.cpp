// Test aid (JT_GUARD=1): put a mark behind every heap block of the game and report blocks whose mark was overwritten.
#include "local_steam.h"
#include "multi.h"
#include <unordered_map>
#include <string>
#include <string.h>
#include <stdio.h>
typedef unsigned char u8; typedef unsigned long long u64;
struct Block { size_t n; void* at[10]; unsigned short k; bool told; };
static std::unordered_map<void*,Block>* g_b; static CRITICAL_SECTION g_c; static const size_t TAIL=32;
static LPVOID (WINAPI *rAlloc)(HANDLE,DWORD,SIZE_T); static BOOL (WINAPI *rFree)(HANDLE,DWORD,LPVOID); static SIZE_T (WINAPI *rSize)(HANDLE,DWORD,LPCVOID); static LPVOID (WINAPI *rRealloc)(HANDLE,DWORD,LPVOID,SIZE_T);
static std::string Where(void* a){ char b[80]; HMODULE m=0; GetModuleHandleExA(6,(LPCSTR)a,&m); char f[MAX_PATH]=""; GetModuleFileNameA(m,f,sizeof f); char* s=strrchr(f,'\\'); sprintf_s(b," %.12s+%llx",s?s+1:"?",(u64)a-(u64)m); return b; }
static void Check(void* p,Block& b,const char* when){
    u8* t=(u8*)p+b.n; int i=0; while(i<(int)TAIL&&t[i]==0xE7) i++; if(i==(int)TAIL||b.told) return; b.told=true; std::string s; for(int k=0;k<b.k;k++) s+=Where(b.at[k]);
    char x[80]=""; for(int k=0;k<16;k++) sprintf_s(x+strlen(x),8,"%02x",t[k]);
    Log("[guard] block %p of %llu bytes overwritten at +%d (%s), bytes %s, allocated by%s",p,(u64)b.n,i,when,x,s.c_str()); }
static void Add(void* p,size_t n){ if(!p) return; memset((u8*)p+n,0xE7,TAIL); Block b={n}; b.k=CaptureStackBackTrace(3,10,b.at,0); EnterCriticalSection(&g_c); (*g_b)[p]=b; LeaveCriticalSection(&g_c); }
static LPVOID WINAPI hAlloc(HANDLE h,DWORD f,SIZE_T n){ void* p=rAlloc(h,f,n+TAIL); Add(p,n); return p; }
static bool Take(void* p,const char* when){ EnterCriticalSection(&g_c); auto i=g_b->find(p); bool ours=i!=g_b->end(); if(ours){ Check(p,i->second,when); g_b->erase(i); } LeaveCriticalSection(&g_c); return ours; }
static BOOL WINAPI hFree(HANDLE h,DWORD f,LPVOID p){ if(p) Take(p,"seen when freed"); return rFree(h,f,p); }
static SIZE_T WINAPI hSize(HANDLE h,DWORD f,LPCVOID p){ EnterCriticalSection(&g_c); auto i=g_b->find((void*)p); size_t n=i!=g_b->end()?i->second.n:(size_t)-1; LeaveCriticalSection(&g_c); return n!=(size_t)-1?n:rSize(h,f,p); }
static LPVOID WINAPI hRealloc(HANDLE h,DWORD f,LPVOID p,SIZE_T n){
    EnterCriticalSection(&g_c); auto i=g_b->find(p); bool ours=i!=g_b->end(); size_t old=ours?i->second.n:0; LeaveCriticalSection(&g_c);
    if(!ours) return rRealloc(h,f,p,n); if(f&HEAP_REALLOC_IN_PLACE_ONLY){ if(n>old) return 0; } Take(p,"seen when resized");
    void* q=rRealloc(h,f,p,n+TAIL); if(q) Add(q,n); else Add(p,old); return q; }
static DWORD WINAPI Scan(void*){ for(;;){ Sleep(250); EnterCriticalSection(&g_c); for(auto& i:*g_b) Check(i.first,i.second,"seen by scan"); LeaveCriticalSection(&g_c); } }
void multi::GuardPoint(const char* where){ // check everything right now
    if(!g_b||!rAlloc) return; EnterCriticalSection(&g_c); for(auto& i:*g_b) Check(i.first,i.second,where); LeaveCriticalSection(&g_c);
    static bool bad; if(!bad&&!HeapValidate(GetProcessHeap(),0,0)){ bad=true; Log("[guard] process heap damaged, first seen %s",where); } }
static bool Patch(HMODULE m,const char* name,void* hook,void** real){
    u8* b=(u8*)m; auto nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew); auto d=(IMAGE_IMPORT_DESCRIPTOR*)(b+nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for(;d->Name;d++){ if(!d->OriginalFirstThunk) continue; auto o=(IMAGE_THUNK_DATA*)(b+d->OriginalFirstThunk); auto f=(IMAGE_THUNK_DATA*)(b+d->FirstThunk);
        for(;o->u1.AddressOfData;o++,f++) if(!IMAGE_SNAP_BY_ORDINAL(o->u1.Ordinal)&&!strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b+o->u1.AddressOfData))->Name,name)){
            DWORD p; VirtualProtect(f,8,PAGE_READWRITE,&p); *real=(void*)f->u1.Function; f->u1.Function=(ULONGLONG)hook; VirtualProtect(f,8,p,&p); return true; } }
    Log("[guard] import %s not found",name); return false; }
void multi::GuardHeap(){
    HMODULE m=GetModuleHandleA("ucrtbase.dll"); if(!m){ Log("[guard] no ucrtbase"); return; } InitializeCriticalSection(&g_c); g_b=new std::unordered_map<void*,Block>(); g_b->reserve(400000);
    bool ok=Patch(m,"HeapSize",hSize,(void**)&rSize)&&Patch(m,"HeapReAlloc",hRealloc,(void**)&rRealloc)&&Patch(m,"HeapFree",hFree,(void**)&rFree)&&Patch(m,"HeapAlloc",hAlloc,(void**)&rAlloc);
    if(ok) CreateThread(0,0,Scan,0,0,0); Log("[guard] heap guard %s",ok?"on":"incomplete"); }
