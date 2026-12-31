// Test console: runs <JT_DIR>\cmd<N>.lua inside the game's frame and logs the result.
#include "local_steam.h"
#include "party.h"
#include <stdio.h>
#include <string.h>
#include <string>
typedef void lua_State;
extern bool g_oldRelay,g_anew; extern bool g_oldPose,g_oldGlow;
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
// "@trace" (test copies only): counts how often every element of the level is started (class table +0x28) and stopped (+0x18). "@fires" writes the counts to
// fires<N>.txt, "number starts stops on ready", and begins anew. Comparing the copies shows at once what happened in one and not in another.
static unsigned g_starts[4096], g_stops[4096]; static bool g_traced;
static void Started(BYTE* e){ unsigned i=*(unsigned short*)(e+0x10); if(i<4096) g_starts[i]++; } static void Stopped(BYTE* e){ unsigned i=*(unsigned short*)(e+0x10); if(i<4096) g_stops[i]++; }
static void* Thunk(void* note,void* real){ // keep the four arguments, tell, go on to the real function
    static BYTE* at,*end; if(!at||at+64>end){ at=(BYTE*)VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); if(!at) return real; end=at+65536; }
    BYTE c[]={0x51,0x52,0x41,0x50,0x41,0x51,0x48,0x83,0xEC,0x28,0x48,0xB8,0,0,0,0,0,0,0,0,0xFF,0xD0,0x48,0x83,0xC4,0x28,0x41,0x59,0x41,0x58,0x5A,0x59,0x48,0xB8,0,0,0,0,0,0,0,0,0xFF,0xE0};
    memcpy(c+12,&note,8); memcpy(c+34,&real,8); BYTE* r=at; memcpy(r,c,sizeof c); at+=64; return r; }
static void Trace(BYTE* game){
    BYTE* tb=*(BYTE**)(game+0x258); if(!tb) return; int n=0; static void** done[512]; static int count;
    for(unsigned i=0,m=*(unsigned*)(tb+0x4008);i<m&&i<2048;i++){ BYTE* e=*(BYTE**)(tb+8+i*8); if(!e) continue; void** v=*(void***)e; bool seen=false; for(int k=0;k<count;k++) seen|=done[k]==v; if(seen||count==512) continue; done[count++]=v; n++;
        DWORD o; VirtualProtect(v+3,24,PAGE_READWRITE,&o); v[5]=Thunk((void*)Started,v[5]); v[3]=Thunk((void*)Stopped,v[3]); VirtualProtect(v+3,24,o,&o); }
    g_traced=true; Log("[trace] %d more kinds of elements",n); }
static void Fires(BYTE* game){
    char f[MAX_PATH]; strcpy_s(f,g_cmd); char* p=strstr(f,"cmd"); while(p&&strstr(p+1,"cmd")) p=strstr(p+1,"cmd"); if(!p) return; std::string s(f,p-f); s+="fires"; s+=p+3; s.replace(s.size()-3,3,"txt"); FILE* o=0; std::string w=s+".tmp"; if(fopen_s(&o,w.c_str(),"w")) return;
    BYTE* tb=*(BYTE**)(game+0x258); for(unsigned i=0,m=*(unsigned*)(tb+0x4008);i<m&&i<2048;i++) if(BYTE* e=*(BYTE**)(tb+8+i*8)) fprintf(o,"%u %u %u %d %d\n",i,g_starts[i],g_stops[i],e[9],e[0xa]);
    fclose(o); MoveFileExA(w.c_str(),s.c_str(),MOVEFILE_REPLACE_EXISTING); memset(g_starts,0,sizeof g_starts); memset(g_stops,0,sizeof g_stops); }
// @sounds: every sound playing now, equal ones together: how many, how many loud enough to hear, how many not mixed, looped, length, volume, place
static void Sounds(){
    HMODULE m=GetModuleHandleA("fmod64.dll"); void** o=*(void***)(B+0x3cdd9e0); if(!m||!o||!*o) return; auto F=[&](const char* n){ return GetProcAddress(m,n); }; typedef int(*II)(void*,int,void*); typedef int(*P1)(void*,void*); typedef int(*P2)(void*,void*,unsigned); typedef int(*P3)(void*,void*,void*,void*);
    static II chan=(II)F("FMOD_System_GetChannel"); static P1 play=(P1)F("FMOD_Channel_IsPlaying"),aud=(P1)F("FMOD_Channel_GetAudibility"),virt=(P1)F("FMOD_Channel_IsVirtual"),cur=(P1)F("FMOD_Channel_GetCurrentSound"),mode=(P1)F("FMOD_Channel_GetMode"),vol=(P1)F("FMOD_Channel_GetVolume"),paus=(P1)F("FMOD_Channel_GetPaused"); static P2 len=(P2)F("FMOD_Sound_GetLength"); static P3 at=(P3)F("FMOD_Channel_Get3DAttributes");
    if(!chan||!play||!aud||!virt||!cur||!mode||!vol||!len||!at||!paus){ Log("[sounds] functions missing"); return; } int all=0,silent=0,paused=0; Log("[sounds] list");
    for(int i=0;i<1024;i++){ void* c=0; int p=0,v=0,z=0; if(chan(*o,i,&c)||!c||play(c,&p)||!p) continue; float a=0,w=0,pos[3]={}; unsigned md=0,l=0; void* s=0; aud(c,&a); virt(c,&v); vol(c,&w); mode(c,&md); paus(c,&z); cur(c,&s); if(s) len(s,&l,1); if(md&0x10) at(c,pos,0,0);
        all++; silent+=a<.001f; paused+=z!=0; Log("[sounds] sound %p channel %llx len %u loop %d 3d %d heard %.4f vol %.3f virtual %d paused %d at %.1f %.1f %.1f",s,(unsigned long long)c,l,(md&6)!=0,(md&0x10)!=0,a,w,v,z,pos[0],pos[1],pos[2]); }
    Log("[sounds] end: %d, silent %d, paused %d",all,silent,paused); }
static void hTick(lua_State* L,void* a,void* b,void* c,void* d){
    static lua_State* boot; static int frame; static bool on;
    if(boot!=L){ boot=L; Log("[mod] game object %p",b); Log("[lua] console %s",Run(L,kBoot,0)?"ready":"failed"); on=false; }
    if(on!=party::Active()){ on=!on; std::string r; Run(L,on?"__jton=true":"__jton=false",0); Log("[party] %s",Run(L,kParty,&r)?r.c_str():"radius patch failed"); }
    if(++frame%10==0&&g_cmd[0]){ FILE* f=_fsopen(g_cmd,"rb",_SH_DENYRW); if(f){ std::string s; char buf[4096]; size_t n; while((n=fread(buf,1,sizeof buf,f))) s.append(buf,n); fclose(f); DeleteFileA(g_cmd);
        if(s=="@invite") party::Invite(); else if(s=="@sounds") Sounds(); else if(s=="@leave") party::Leave(); else if(!s.compare(0,8,"@colour ")) Log("[test] colour %s",party::Choose(atoi(s.c_str()+8))?"chosen":"taken"); else if(s=="@oldpose") g_oldPose=!g_oldPose; else if(s=="@oldglow"){ g_oldGlow=!g_oldGlow; Log("[test] glow %s",g_oldGlow?"old":"new"); } else if(s=="@oldrelay"){ g_oldRelay=!g_oldRelay; Log("[test] old relay %d",g_oldRelay); } else if(s=="@again") g_anew=true; else if(s=="@trace") Trace((BYTE*)b); else if(s=="@fires") Fires((BYTE*)b); else if(!s.compare(0,6,"@poke ")) local::Poke(atoi(s.c_str()+6)); 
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
