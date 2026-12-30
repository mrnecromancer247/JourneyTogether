#include "local_steam.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <share.h>
#include <vector>
#include <deque>
#include <algorithm>
typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8;

// Same shape as the SDK class; MSVC decides the vtable order of the overloads.
class CCallbackBase {
public:
    virtual void Run(void* p) = 0;
    virtual void Run(void* p, bool ioFail, u64 call) = 0;
    virtual int GetCallbackSizeBytes() = 0;
    u8 flags; int iCallback;
};

#pragma pack(push, 8)
struct LobbyEnter { u64 lobby; u32 perm; bool locked; u32 response; };            // 504
struct LobbyDataUpdate { u64 lobby, member; u8 ok; };                             // 505
struct LobbyChatUpdate { u64 lobby, user, by; u32 change; };                      // 506
struct LobbyChatMsg { u64 lobby, user; u8 type; u32 id; };                        // 507
struct LobbyMatchList { u32 count; };                                             // 510
struct LobbyCreated { int result; u64 lobby; };                                   // 513
struct P2PRequest { u64 remote; };                                                // 1202
#pragma pack(pop)

const int NP = 4, NL = 8, NM = 16, NKV = 16, NCHAT = 32, NPKT = 1024, NEV = 64, PKT = 4096;
struct KV { char k[64], v[256]; };
struct Chat { u64 user; int len; u8 type; u8 data[PKT]; };
struct Lobby { u64 id, owner; int limit, type, joinable, n; u64 m[NM]; int nkv; KV kv[NKV]; u32 chatSeq; Chat chat[NCHAT]; };
struct Packet { u64 from; double due; int len, chan; u8 data[PKT]; };
struct Ev { int id, size; u8 data[48]; };
struct Peer { u32 pid; u64 id; ULONGLONG beat; u32 pw, pr; Packet pkt[NPKT]; u32 ew, er; Ev ev[NEV]; };
struct Shared { u32 nextLobby; Peer peer[NP]; Lobby lobby[NL]; };

static Shared* S; static HANDLE g_mx; static int g_self = -1;
struct Lock { Lock(){ WaitForSingleObject(g_mx, INFINITE);} ~Lock(){ ReleaseMutex(g_mx);} };
// A bad network for tests: runtime/net.txt holds "delay jitter loss" (one way, ms, ms, percent), read again every second, so it can be changed while the copies run.
static double Now(){ static LARGE_INTEGER f; if(!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart*1000./f.QuadPart; } // the same for all copies
static float g_delay,g_jitter,g_loss; static volatile ULONGLONG g_ghost=5000; /* a dead copy stays in the lobby for so long (net.txt, 4th number, seconds; 5 when absent) */ static double g_last[4]; static u32 g_sent,g_lost;
static void ReadNet(){ static double at=-1e9; double t=Now(); if(t-at<1000) return; at=t; char f[MAX_PATH]=""; GetEnvironmentVariableA("JT_DIR",f,sizeof f); strcat_s(f,"\\net.txt"); float v[4]={0,0,0,5};
    if(FILE* h=_fsopen(f,"r",_SH_DENYNO)){ if(fscanf_s(h,"%f %f %f %f",v,v+1,v+2,v+3)<1) v[0]=v[1]=v[2]=0; fclose(h); } g_ghost=(ULONGLONG)(v[3]*1000);
    if(v[0]!=g_delay||v[1]!=g_jitter||v[2]!=g_loss){ g_delay=v[0]; g_jitter=v[1]; g_loss=v[2]; Log("[local] network: %.0f ms one way, up to %.0f more, %.1f%% lost (before: sent %u, lost %u)",g_delay,g_jitter,g_loss,g_sent,g_lost); g_sent=g_lost=0; } }
static float Chance(){ static u32 x=GetCurrentProcessId()*2654435761u|1; x^=x<<13; x^=x>>17; x^=x<<5; return (x>>8)/16777216.f; }
static u64 IdOf(int i){ return 0x0110000100000000ull | (0x7E570001u + i); }
u64 local::SelfId(){ return IdOf(g_self); }
static int IndexOf(u64 id){ for(int i=0;i<NP;i++) if(IdOf(i)==id && S->peer[i].pid) return i; return -1; }

static void PushEv(int peer, int id, const void* d, int n){
    if(peer<0) return; Peer& p=S->peer[peer];
    if(p.ew-p.er>=NEV){ p.er++; Log("[local] event queue overflow"); }
    Ev& e=p.ev[p.ew%NEV]; e.id=id; e.size=n; memset(e.data,0,sizeof e.data); memcpy(e.data,d,n); p.ew++;
}
static Lobby* Find(u64 id){ if(id) for(auto& l:S->lobby) if(l.id==id) return &l; return 0; }
static void ToLobby(Lobby* l,int id,const void* d,int n){ for(int i=0;i<l->n;i++) PushEv(IndexOf(l->m[i]),id,d,n); }
static void RemoveMember(Lobby* l,u64 who,u32 change){
    for(int i=0;i<l->n;i++) if(l->m[i]==who){
        memmove(&l->m[i],&l->m[i+1],(l->n-i-1)*8); l->n--;
        if(!l->n){ l->id=0; return; }
        if(l->owner==who) l->owner=l->m[0];
        LobbyChatUpdate u={l->id,who,who,change}; ToLobby(l,506,&u,sizeof u); return;
    }
}
static void Reap(){ // drop crashed copies
    ULONGLONG now=GetTickCount64();
    for(int i=0;i<NP;i++) if(i!=g_self && S->peer[i].pid && now-S->peer[i].beat>g_ghost){
        Log("[local] copy %d is gone",i+1);
        for(auto& l:S->lobby) if(l.id) RemoveMember(&l,IdOf(i),4);
        S->peer[i].pid=0;
    }
}
static DWORD WINAPI Beat(void*){ for(;;){ { Lock k; S->peer[g_self].beat=GetTickCount64(); Reap(); } Sleep(500);} }

bool local::Init(int inst){
    if(inst<1||inst>NP) return false;
    g_mx=CreateMutexA(0,FALSE,"Local\\JourneyTogether.mx");
    HANDLE m=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(Shared),"Local\\JourneyTogether.v3");
    if(!g_mx||!m) return false;
    S=(Shared*)MapViewOfFile(m,FILE_MAP_ALL_ACCESS,0,0,0); if(!S) return false;
    Lock k; g_self=inst-1; Peer& p=S->peer[g_self];
    if(p.pid && GetTickCount64()-p.beat<5000){ Log("[local] slot %d is busy",inst); return false; }
    ReadNet(); if(g_ghost<=5000) for(auto& l:S->lobby) if(l.id) RemoveMember(&l,IdOf(g_self),4); // else: still listed, nobody is told that I went and came
    p.pid=GetCurrentProcessId(); p.id=IdOf(g_self); p.beat=GetTickCount64(); p.pw=p.pr=p.ew=p.er=0;
    CreateThread(0,0,Beat,0,0,0);
    Log("[local] ready, copy %d, id %llu",inst,SelfId()); return true;
}

// ---- callbacks -------------------------------------------------------------
struct Pending { CCallbackBase* cb; u64 call; Ev ev; };
static std::vector<std::pair<int,CCallbackBase*>> g_cbs;
static std::vector<Pending> g_results;         // finished calls waiting for / holding a receiver
static u64 g_call=0x7E57000000000000ull;
static bool Mine(int id){ return id==333||(id>=504&&id<=507)||id==512||id==1202||id==1203; }
static u64 Finish(int id,const void* d,int n){ Pending p={}; p.call=++g_call; p.ev.id=id; p.ev.size=n; memcpy(p.ev.data,d,n); g_results.push_back(p); return p.call; }

bool local::RegisterCallback(void* c,int id){ if(!Mine(id)) return false; auto cb=(CCallbackBase*)c; cb->flags|=1; cb->iCallback=id; g_cbs.push_back({id,cb}); Log("[local] callback %d",id); return true; }
bool local::UnregisterCallback(void* c){ size_t n=g_cbs.size(); g_cbs.erase(std::remove_if(g_cbs.begin(),g_cbs.end(),[&](auto& x){return x.second==c;}),g_cbs.end()); return n!=g_cbs.size(); }
bool local::RegisterCallResult(void* c,u64 call){ if((call>>48)!=0x7E57) return false; for(auto& p:g_results) if(p.call==call) p.cb=(CCallbackBase*)c; return true; }
bool local::UnregisterCallResult(void* c,u64 call){ if((call>>48)!=0x7E57) return false; g_results.erase(std::remove_if(g_results.begin(),g_results.end(),[&](auto& p){return p.call==call&&p.cb==c;}),g_results.end()); return true; }

static u64 g_accepted[NP]; static bool g_asked[NP];
void local::Pump(){
    if(!S) return;
    std::vector<Pending> done;
    for(size_t i=0;i<g_results.size();) if(g_results[i].cb){ done.push_back(g_results[i]); g_results.erase(g_results.begin()+i);} else i++;
    for(auto& p:done) p.cb->Run(p.ev.data,false,p.call);
    std::vector<Ev> evs;
    { Lock k; Peer& me=S->peer[g_self];
      while(me.er!=me.ew) evs.push_back(me.ev[me.er++%NEV]);
      for(u32 r=me.pr;r!=me.pw;r++){ int i=IndexOf(me.pkt[r%NPKT].from);
        if(me.pkt[r%NPKT].len<0||me.pkt[r%NPKT].due>Now()) continue;
        if(i>=0&&!g_accepted[i]&&!g_asked[i]){ g_asked[i]=true; Ev e={1202,8}; P2PRequest q={IdOf(i)}; memcpy(e.data,&q,8); evs.push_back(e);} } }
    for(auto& e:evs){ auto copy=g_cbs; for(auto& c:copy) if(c.first==e.id) c.second->Run(e.data); }
}

static void CheckSingle(){ for(auto& l:S->lobby) if(l.id) for(int i=0;i<l.n;i++) if(l.m[i]==local::SelfId()) Log("[local] WARNING: already in lobby %llx, Steam allows only one",l.id); }
void local::Invite(u64 lobby){ char v[8]=""; GetEnvironmentVariableA("JT_INVITE",v,sizeof v); int t=atoi(v); if(!t) return;
    Lock k; u64 d[2]={lobby,SelfId()}; Log("[local] inviting copy %d",t); PushEv(IndexOf(IdOf(t-1)),333,d,sizeof d); }

// ---- ISteamMatchmaking009 --------------------------------------------------
struct Filter{ char k[64],v[256]; int cmp; };
static std::vector<Filter> g_filters; static std::vector<u64> g_found;
static const char* Get(Lobby* l,const char* k){ for(int i=0;i<l->nkv;i++) if(!_stricmp(l->kv[i].k,k)) return l->kv[i].v; return ""; }
class MM { public:
 virtual int GetFavoriteGameCount(){return 0;}
 virtual bool GetFavoriteGame(int,void*,void*,void*,void*,void*,void*){return false;}
 virtual int AddFavoriteGame(u32,u32,u32,u32,u32,u32){return 0;}
 virtual bool RemoveFavoriteGame(u32,u32,u32,u32,u32){return false;}
 virtual u64 RequestLobbyList(){
    Lock k; g_found.clear();
    for(auto& l:S->lobby){ if(!l.id||!l.joinable||l.n>=l.limit) continue;
        if(l.type!=2) continue; // like Steam: only public lobbies are listed
        bool in=false,ok=true; for(int i=0;i<l.n;i++) in|=l.m[i]==local::SelfId();
        for(auto& f:g_filters){ bool eq=!strcmp(Get(&l,f.k),f.v); if(f.cmp==0&&!eq) ok=false; if(f.cmp==3&&eq) ok=false; }
        if(ok&&!in) g_found.push_back(l.id); }
    g_filters.clear(); LobbyMatchList r={(u32)g_found.size()}; return Finish(510,&r,sizeof r); }
 virtual void AddStringFilter(const char* k,const char* v,int cmp){ Filter f={}; strncpy_s(f.k,k,_TRUNCATE); strncpy_s(f.v,v,_TRUNCATE); f.cmp=cmp; g_filters.push_back(f); }
 virtual void AddNumericalFilter(const char*,int,int){}
 virtual void AddNearFilter(const char*,int){}
 virtual void AddSlotsFilter(int){}
 virtual void AddDistanceFilter(int){}
 virtual void AddCountFilter(int){}
 virtual void AddCompatibleFilter(u64){}
 virtual u64* GetLobbyByIndex(u64* out,int i){ *out=(size_t)i<g_found.size()?g_found[i]:0; return out; }
 virtual u64 CreateLobby(int type,int limit){
    Lock k; CheckSingle(); LobbyCreated r={2,0};
    for(auto& l:S->lobby) if(!l.id){ memset(&l,0,sizeof l); l.id=0x0186000000000000ull|(0x1000+ ++S->nextLobby); l.owner=l.m[0]=local::SelfId(); l.n=1;
        l.limit=limit>NM?NM:limit; l.type=type; l.joinable=1; r.result=1; r.lobby=l.id;
        LobbyEnter e={l.id,0,false,1}; PushEv(g_self,504,&e,sizeof e); break; }
    Log("[local] CreateLobby type %d limit %d -> %llx",type,limit,r.lobby); return Finish(513,&r,sizeof r); }
 virtual u64 JoinLobby(u64 id){
    Lock k; CheckSingle(); Lobby* l=Find(id); LobbyEnter e={id,0,false,1}; bool in=false;
    if(!l) e.response=2; else { for(int i=0;i<l->n;i++) in|=l->m[i]==local::SelfId(); if(!in&&l->n>=l->limit) e.response=4; }
    if(e.response==1&&!in){ LobbyChatUpdate u={id,local::SelfId(),local::SelfId(),1}; ToLobby(l,506,&u,sizeof u); l->m[l->n++]=local::SelfId(); }
    if(e.response==1){ LobbyDataUpdate d={id,id,1}; PushEv(g_self,505,&d,sizeof d); }
    Log("[local] JoinLobby %llx -> %u",id,e.response); return Finish(504,&e,sizeof e); }
 virtual void LeaveLobby(u64 id){ Lock k; Lobby* l=Find(id); if(l) RemoveMember(l,local::SelfId(),2); Log("[local] LeaveLobby %llx",id); }
 virtual bool InviteUserToLobby(u64,u64){return false;}
 virtual int GetNumLobbyMembers(u64 id){ Lock k; Lobby* l=Find(id); return l?l->n:0; }
 virtual u64* GetLobbyMemberByIndex(u64* out,u64 id,int i){ Lock k; Lobby* l=Find(id); *out=l&&i>=0&&i<l->n?l->m[i]:0; return out; }
 virtual const char* GetLobbyData(u64 id,const char* key){ static char b[256]; Lock k; Lobby* l=Find(id); strcpy_s(b,l?Get(l,key):""); return b; }
 virtual bool SetLobbyData(u64 id,const char* key,const char* v){
    Lock k; Lobby* l=Find(id); if(!l) return false; int i=0; while(i<l->nkv&&_stricmp(l->kv[i].k,key)) i++;
    if(i==NKV) return false; if(i==l->nkv) l->nkv++; strncpy_s(l->kv[i].k,key,_TRUNCATE); strncpy_s(l->kv[i].v,v,_TRUNCATE);
    LobbyDataUpdate d={id,id,1}; ToLobby(l,505,&d,sizeof d); return true; }
 virtual int GetLobbyDataCount(u64 id){ Lock k; Lobby* l=Find(id); return l?l->nkv:0; }
 virtual bool GetLobbyDataByIndex(u64,int,char*,int,char*,int){return false;}
 virtual bool DeleteLobbyData(u64,const char*){return false;}
 virtual const char* GetLobbyMemberData(u64,u64,const char*){return "";}
 virtual void SetLobbyMemberData(u64,const char*,const char*){}
 virtual bool SendLobbyChatMsg(u64 id,const void* d,int n){
    Lock k; Lobby* l=Find(id); static int seen; if(seen++<40) Log("[local] chat send %d bytes lobby %llx found %d",n,id,l!=0); if(!l||n<0||n>PKT) return false; u32 s=l->chatSeq++; Chat& c=l->chat[s%NCHAT];
    c.user=local::SelfId(); c.len=n; c.type=1; memcpy(c.data,d,n); LobbyChatMsg m={id,c.user,1,s}; ToLobby(l,507,&m,sizeof m); return true; }
 virtual int GetLobbyChatEntry(u64 id,int i,u64* user,void* d,int cb,int* type){
    Lock k; Lobby* l=Find(id); if(!l||(u32)i>=l->chatSeq||l->chatSeq-(u32)i>NCHAT) return 0; Chat& c=l->chat[(u32)i%NCHAT];
    if(user)*user=c.user; if(type)*type=c.type; int n=c.len<cb?c.len:cb; memcpy(d,c.data,n); static int seen; if(seen++<40) Log("[local] chat read #%d from %llu: %d bytes",i,c.user,n); return n; }
 virtual bool RequestLobbyData(u64 id){ Lock k; Lobby* l=Find(id); if(!l) return false; LobbyDataUpdate d={id,id,1}; PushEv(g_self,505,&d,sizeof d); return true; }
 virtual void SetLobbyGameServer(u64,u32,u32,u64){}
 virtual bool GetLobbyGameServer(u64,void*,void*,void*){return false;}
 virtual bool SetLobbyMemberLimit(u64 id,int n){ Lock k; Lobby* l=Find(id); if(!l) return false; l->limit=n>NM?NM:n; return true; }
 virtual int GetLobbyMemberLimit(u64 id){ Lock k; Lobby* l=Find(id); return l?l->limit:0; }
 virtual bool SetLobbyType(u64 id,int t){ Lock k; Lobby* l=Find(id); if(!l) return false; l->type=t; return true; }
 virtual bool SetLobbyJoinable(u64 id,bool j){ Lock k; Lobby* l=Find(id); if(!l) return false; l->joinable=j; return true; }
 virtual u64* GetLobbyOwner(u64* out,u64 id){ Lock k; Lobby* l=Find(id); *out=l?l->owner:0; return out; }
 virtual bool SetLobbyOwner(u64 id,u64 o){ Lock k; Lobby* l=Find(id); if(!l) return false; l->owner=o; return true; }
 virtual bool SetLinkedLobby(u64,u64){return false;}
};

// ---- ISteamNetworking005 ---------------------------------------------------
struct P2PState { u8 active,connecting,err,relay; int bytes,packets; u32 ip; unsigned short port; };
static Packet* Next(int chan){ // oldest readable packet; unaccepted senders stay queued
    Peer& me=S->peer[g_self]; double now=Now();
    for(u32 r=me.pr;r!=me.pw;r++){ Packet& p=me.pkt[r%NPKT]; int i=IndexOf(p.from);
        if(i<0) p.len=-1; if(p.len>=0&&p.chan==chan&&g_accepted[i]&&p.due<=now) return &p; }
    while(me.pr!=me.pw&&me.pkt[me.pr%NPKT].len<0) me.pr++;
    return 0; }
class Net { public:
 virtual bool SendP2PPacket(u64 to,const void* d,u32 n,int type,int chan){
    Lock k; int i=IndexOf(to); static int seen; if(seen++<15) Log("[local] P2P send %u bytes to %llu type %d chan %d peer %d",n,to,type,chan,i); if(n>PKT){ Log("[local] packet too big: %u",n); return false; }
    if(i<0) return false; g_accepted[i]=to; Peer& p=S->peer[i];
    if(type<2&&p.pw-p.pr>=NPKT/2) return true; // a real network drops too
    if(p.pw-p.pr>=NPKT){ if(type>=2) Log("[local] reliable packet lost, queue full"); return type<2; }
    ReadNet(); double due=0; g_sent++; if(g_delay>0||g_jitter>0||g_loss>0){ due=Now()+g_delay+g_jitter*Chance(); bool lost=Chance()*100<g_loss; if(lost){ g_lost++; if(type<2) return true; due+=2*g_delay+100; } // reliable: sent once more
        if(type>=2){ if(due<g_last[i]) due=g_last[i]; g_last[i]=due; } }
    Packet& q=p.pkt[p.pw%NPKT]; q.due=due; q.from=local::SelfId(); q.len=n; q.chan=chan; memcpy(q.data,d,n); p.pw++; return true; }
 virtual bool IsP2PPacketAvailable(u32* n,int chan){ Lock k; Packet* p=Next(chan); if(n)*n=p?p->len:0; return p!=0; }
 virtual bool ReadP2PPacket(void* d,u32 cb,u32* n,u64* from,int chan){
    Lock k; Packet* p=Next(chan); if(!p) return false; u32 c=(u32)p->len<cb?p->len:cb; memcpy(d,p->data,c); if(n)*n=c; if(from)*from=p->from; p->len=-1;
    Peer& me=S->peer[g_self]; while(me.pr!=me.pw&&me.pkt[me.pr%NPKT].len<0) me.pr++; return true; }
 virtual bool AcceptP2PSessionWithUser(u64 id){ Lock k; int i=IndexOf(id); if(i<0) return false; g_accepted[i]=id; g_asked[i]=false; Log("[local] accept P2P %llu",id); return true; }
 virtual bool CloseP2PSessionWithUser(u64 id){ Lock k; int i=IndexOf(id); if(i<0) return false;
    g_accepted[i]=0; g_asked[i]=false;
    Peer& me=S->peer[g_self]; for(u32 r=me.pr;r!=me.pw;r++) if(me.pkt[r%NPKT].from==id) me.pkt[r%NPKT].len=-1; Log("[local] close P2P %llu",id); return true; }
 virtual bool CloseP2PChannelWithUser(u64,int){return true;}
 virtual bool GetP2PSessionState(u64 id,P2PState* s){ Lock k; int i=IndexOf(id); memset(s,0,sizeof *s); if(i<0||!g_accepted[i]) return false; s->active=1; return true; }
 virtual bool AllowP2PPacketRelay(bool){return true;}
 virtual u32 L0(){return 0;} virtual u32 L1(){return 0;} virtual u32 L2(){return 0;} virtual bool L3(){return false;} virtual bool L4(){return false;}
 virtual bool L5(){return false;} virtual bool L6(){return false;} virtual bool L7(){return false;} virtual bool L8(){return false;} virtual bool L9(){return false;}
 virtual bool L10(){return false;} virtual bool L11(){return false;} virtual int L12(){return 0;} virtual int L13(){return 0;}
};
static MM g_mm; static Net g_net;
void* local::Matchmaking(){ return &g_mm; }
void* local::Networking(){ return &g_net; }
void local::Poke(int c){ const u32 d[5]={0xfa57edd1,0xe15bac40,0xbabecafe,0x080081e5,0x31052017}; Log("[local] poke copy %d: %d",c,g_net.SendP2PPacket(IdOf(c-1),d,20,2,0)); }

// ---- pass-through wrappers with a few methods replaced ----------------------
struct Proxy { void** vt; void* real; };
static void* Wrap(void* real,int slots){
    u8* code=(u8*)VirtualAlloc(0,slots*32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); void** vt=new void*[slots];
    for(int i=0;i<slots;i++){ u8* c=code+i*32; vt[i]=c;   // mov rcx,[rcx+8]; mov rax,[rcx]; jmp [rax+i*8]
        const u8 a[]={0x48,0x8B,0x49,0x08,0x48,0x8B,0x01,0xFF,0xA0}; memcpy(c,a,9); *(u32*)(c+9)=i*8; }
    Proxy* p=new Proxy{vt,real}; return p; }
static u64* FakeGetSteamID(void*,u64* out){ *out=local::SelfId(); return out; }
static bool Yes(){ return true; }
void* local::WrapUser(void* r){ static void* w; if(!w){ w=Wrap(r,32); ((Proxy*)w)->vt[2]=(void*)FakeGetSteamID; } return w; }
static bool Achieved(void*,const char* name){ Log("[local] achievement %s",name); return true; } // never goes to Steam from a test copy
void* local::WrapStats(void* r){ static void* w; if(!w){ w=Wrap(r,48); for(int i:{3,4,5,7,8,10,21}) ((Proxy*)w)->vt[i]=(void*)Yes; ((Proxy*)w)->vt[7]=(void*)Achieved; } return w; }

// The game picks who dials whom by comparing persona-name hashes, so test players need distinct names.
static const char* NameOf(u64 id){ // other names for a test: runtime/names.txt, one a line, UTF-8
    static char own[16][256]; static bool read; if(!read){ read=true; char f[MAX_PATH]=""; GetEnvironmentVariableA("JT_DIR",f,sizeof f); strcat_s(f,"\\names.txt"); if(FILE* h=_fsopen(f,"rb",_SH_DENYNO)){ for(auto& o:own) if(fgets(o,sizeof o,h)) o[strcspn(o,"\r\n")]=0; fclose(h); } }
    for(int i=0;i<16;i++) if(IdOf(0)+i==id&&own[i][0]) return own[i]; // more than four: for the end screen
    static const char* n[NP]={"Traveller 1","Traveller 2","Traveller 3","\xd0\xa1\xd1\x82\xd1\x80\xd0\xb0\xd0\xbd\xd0\xbd\xd0\xb8\xd0\xba" " 4"}; for(int i=0;i<NP;i++) if(IdOf(i)==id) return n[i]; return 0; }
static const char* SelfName(void*){ return NameOf(local::SelfId()); }
static const char* FriendName(Proxy* p,u64 id){ if(const char* n=NameOf(id)) return n; return ((const char*(*)(void*,u64))(*(void***)p->real)[7])(p->real,id); }
void* local::WrapFriends(void* r){ static void* w; if(!w){ w=Wrap(r,80); ((Proxy*)w)->vt[0]=(void*)SelfName; ((Proxy*)w)->vt[7]=(void*)FriendName; } return w; }
