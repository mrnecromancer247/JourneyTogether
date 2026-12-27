// Test console: runs <JT_DIR>\cmd<N>.lua inside the game's frame and logs the result.
#include "local_steam.h"
#include "party.h"
#include <stdio.h>
#include <string.h>
#include <string>
typedef void lua_State;
extern bool g_oldPose;
static BYTE* B; static char g_cmd[MAX_PATH];
static int  Load(lua_State* L,const char* s,size_t n){ return ((int(*)(void*,const char*,size_t,const char*,const char*))(B+0x31e210))(L,s,n,"=jt",0); }
static int  PCall(lua_State* L,int a,int r){ return ((int(*)(void*,int,int,int,__int64,void*))(B+0x31c3d0))(L,a,r,0,0,0); }
static const char* ToStr(lua_State* L,int i){ return ((const char*(*)(void*,int,size_t*))(B+0x31b3b0))(L,i,0); }
static int  GetTop(lua_State* L){ return ((int(*)(void*))(B+0x31aec0))(L); }
static void SetTop(lua_State* L,int i){ ((void(*)(void*,int))(B+0x31aee0))(L,i); }
static bool Run(lua_State* L,const std::string& s,std::string* out){
    int top=GetTop(L); bool ok=Load(L,s.c_str(),s.size())==0&&PCall(L,0,1)==0; const char* r=ToStr(L,-1);
    if(!ok) Log("[lua] error: %s",r?r:"?"); else if(out&&r) *out=r; SetTop(L,top); return ok; }
typedef void (*TickFn)(lua_State*,void*,void*,void*,void*);
static TickFn rTick;
// Friends may pair at any distance: the game normally wants 15..80 m and drops past 100 m.
static const char* kParty=
 "local v=Vars.Lobby if not __jtr then __jtr={v.kJoinRadiusNear(),v.kJoinRadiusFar(),v.kLeaveRadius()} end\n"
 "local r=__jton and {0,1e6,1e6} or __jtr v.kJoinRadiusNear(r[1]) v.kJoinRadiusFar(r[2]) v.kLeaveRadius(r[3])\n"
 "return 'radius '..v.kJoinRadiusNear()..' '..v.kJoinRadiusFar()..' '..v.kLeaveRadius()";
static const char* kBoot=
 "local old=Tick __jt={}\n"
 "function out(...) local t={} for i=1,select('#',...) do t[i]=tostring((select(i,...))) end __jt[#__jt+1]=table.concat(t,' ') end\n"
 "function Tick(game,gt,input) if old then old(game,gt,input) end\n"
 " if __jthang then __jthang=nil pcall(function() game:matchmaker():Disconnect() end) end\n"
 " local f=__jtcmd __jtcmd=nil if f then local ok,e=pcall(f,game,input) if not ok then out('error',e) end end\n"
 " if __jteach then local ok,e=pcall(__jteach,game,input) if not ok then out('each error',e) __jteach=nil end end end";
// Matchmaker: +0x30 lobby id, +0x41f in a room, +0x41e join pending, +0x420 busy; 0x100030 is its own LeaveRoom.
static void SyncRoom(void* game){
    BYTE* m=*(BYTE**)((BYTE*)game+0x180); if(!m) return;
    // The game never clears "join pending" when a join fails, and then it never joins anything again.
    static ULONGLONG since; ULONGLONG now=GetTickCount64(); bool refused=party::TakeJoinRefused(); if(!m[0x41e]) since=0; else if(!since) since=now;
    if(m[0x41e]&&(refused||now-since>15000)){ Log("[room] join request dropped%s",refused?"":" (no answer)"); m[0x41e]=0; since=0; }
    if(!m[0x41f]||m[0x420]) return; uint64_t l=*(uint64_t*)(m+0x30);
    if(party::StaleRoom(l)){ Log("[room] game leaves stale room %llx",l); ((void(*)(void*))(B+0x100030))(m); } }
static void hTick(lua_State* L,void* a,void* b,void* c,void* d){
    static lua_State* boot; static int frame; static bool on;
    if(boot!=L){ boot=L; Log("[mod] game object %p",b); Log("[lua] console %s",Run(L,kBoot,0)?"ready":"failed"); on=false; }
    if(on!=party::Active()){ on=!on; std::string r; Run(L,on?"__jton=true":"__jton=false",0); Log("[party] %s",Run(L,kParty,&r)?r.c_str():"radius patch failed"); }
    if(++frame%10==0&&g_cmd[0]){ FILE* f=_fsopen(g_cmd,"rb",_SH_DENYRW); if(f){ std::string s; char buf[4096]; size_t n; while((n=fread(buf,1,sizeof buf,f))) s.append(buf,n); fclose(f); DeleteFileA(g_cmd);
        if(s=="@invite") party::Invite(); else if(s=="@leave") party::Leave(); else if(s=="@oldpose") g_oldPose=!g_oldPose; else if(!s.compare(0,6,"@poke ")) local::Poke(atoi(s.c_str()+6)); 
        else if(!s.compare(0,5,"@ptr ")){ // @ptr <object ids>: where these level objects are in memory (test scripts read them)
            size_t i=5; while(i<s.size()){ size_t e=s.find(' ',i); if(e==std::string::npos) e=s.size(); std::string id=s.substr(i,e-i); i=e+1; int top=GetTop(L); std::string q="return Names['"+id+"']";
                if(!Load(L,q.c_str(),q.size())&&!PCall(L,0,1)){ void** u=((void**(*)(void*,int))(B+0x31b510))(L,-1); Log("[ptr] %s %p",id.c_str(),u?*u:0); } SetTop(L,top); } } else
        Run(L,"__jtcmd=function(game,input) "+s+"\nend",0); } }
    if(party::Ready()) SyncRoom(b);
    if(party::TakeHangUp()) Run(L,"__jthang=true",0);
    rTick(L,a,b,c,d);
    std::string o; if(frame%10==1&&Run(L,"local s=table.concat(__jt,'\\n') __jt={} return s",&o)&&!o.empty()) Log("[lua] %s",o.c_str());
}
bool InstallConsole(const char* dir,int inst){
    B=(BYTE*)GetModuleHandleA(0); if(inst){ sprintf_s(g_cmd,"%s\\cmd%d.lua",dir,inst); DeleteFileA(g_cmd); }
    BYTE* site=B+0xddafd; if(site[0]!=0xE8||site+5+*(int*)(site+1)!=B+0xdf2e0) return false;
    const BYTE leave[]={0x48,0x89,0x5C,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x55}; if(memcmp(B+0x100030,leave,sizeof leave)) return false;
    rTick=(TickFn)(B+0xdf2e0); BYTE* near_=0;
    for(BYTE* p=B-0x10000;p>B-0x40000000&&!near_;p-=0x10000) near_=(BYTE*)VirtualAlloc(p,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!near_) return false; BYTE j[14]={0xFF,0x25,0,0,0,0}; void* t=(void*)hTick; memcpy(j+6,&t,8); memcpy(near_,j,14);
    DWORD o; VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&o); *(int*)(site+1)=(int)(near_-(site+5)); VirtualProtect(site,5,o,&o); FlushInstructionCache(GetCurrentProcess(),site,5); return true; }
