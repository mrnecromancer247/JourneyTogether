#include "local_steam.h"
#include "party.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <share.h>
#include <vector>
#include <deque>
#include <algorithm>
typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8;
class CCallbackBase { public: virtual void Run(void* p)=0; virtual void Run(void* p,bool fail,u64 call)=0; virtual int GetCallbackSizeBytes()=0; u8 flags=0; int iCallback=0; };
#pragma pack(push,8)
struct LobbyEnter { u64 lobby; u32 perm; bool locked; u32 response; };
struct LobbyChatUpdate { u64 lobby, user, by; u32 change; };
struct LobbyChatMsg { u64 lobby, user; u8 type; u32 id; };
struct LobbyCreated { int result; u64 lobby; };
struct JoinRequested { u64 lobby, from; };
#pragma pack(pop)
struct Proxy { void** vt; void* real; };
void* WrapInterface(void* real,int slots,void*** vtable){ // forwards every method; callers then replace some of them
    u8* code=(u8*)VirtualAlloc(0,slots*32,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); void** vt=new void*[slots];
    for(int i=0;i<slots;i++){ u8* c=code+i*32; vt[i]=c;   // mov rcx,[rcx+8]; mov rax,[rcx]; jmp [rax+i*8]
        const u8 a[]={0x48,0x8B,0x49,0x08,0x48,0x8B,0x01,0xFF,0xA0}; memcpy(c,a,9); *(u32*)(c+9)=i*8; }
    *vtable=vt; return new Proxy{vt,real}; }

static party::Backend S; static bool g_ready;
template<class R,class... A> static R Call(void* o,int slot,A... a){ return ((R(*)(void*,A...))(*(void***)o)[slot])(o,a...); }
enum { mmList=4, mmAt=12, mmCreate=13, mmJoin=14, mmLeave=15, mmCount=17, mmMember=18, mmGetData=19, mmSetData=20, mmChat=26, mmChatGet=27, mmLimit=31, mmType=33, mmOwner=35 };
enum { netSend=0, netAvail=1, netRead=2, netAccept=3, netClose=4, netState=6 };
static const u64 ROOM=0x018600007E570AA0ull;      // the virtual meeting room, never sent to Steam
static const int CTRL=7, EXTRA=8;                 // our own P2P channels (control, multi.cpp); the game uses 0
static const char* KEY="journeytogether"; 
#ifdef JT_TWO                                     // the two-player build (build.bat two); the versions never mix
static const char* VER="two-2"; static const int LIMIT=2;
#else
static const char* VER="7"; static const int LIMIT=4;
#endif

static u64 g_self, g_party, g_peer;               // g_peer: the one member the game itself is linked to
struct Mate{ u64 id, partner; ULONGLONG heard, odd; bool in; int level=-1; bool still=false, onWay=false, walked=false; ULONGLONG moved=0; float spot[3]={}; int colour=0; u32 ticket=0; }; static std::vector<Mate> g_members; // the others in the party
static std::deque<std::pair<std::string,u64>> g_news; void party::Say(const char* t,u64 who){ g_news.push_back({t,who}); }
bool party::TakeNotice(std::string* t,u64* who){ if(g_news.empty()) return false; *t=g_news.front().first; *who=g_news.front().second; g_news.pop_front(); return true; }
static Mate* Find(u64 id){ for(auto& m:g_members) if(m.id==id) return &m; return 0; }
// Friends we have just left: their last packets look like a new call, and the game would answer and hang in a dead link.
static std::vector<std::pair<u64,ULONGLONG>> g_former; static bool Former(u64 id){ ULONGLONG now=GetTickCount64(); for(auto& f:g_former) if(f.first==id&&now<f.second) return true; return false; }
static bool g_joining, g_wantInvite;
// The game never searches for strangers while the mod is on, not even without a party (the user's wish): without friends it waits in the virtual room alone.
static bool Busy(){ return true; }
static u64 g_gameLobby;                           // real lobby the game itself is in
static bool g_in, g_peerIn, g_announced;          // who is in the virtual room
static bool g_listVirtual, g_connected, g_hangUp; // g_connected: the game's own call with the friend is open
static std::deque<std::vector<u8>> g_q;           // channel 0 packets for the game
struct Msg{ u64 user; std::vector<u8> d; }; static std::vector<Msg> g_chat;
static ULONGLONG g_beat;
struct Ev{ int id; u8 d[48]; }; static std::deque<Ev> g_events;
struct Pend{ CCallbackBase* cb; u64 call; Ev ev; }; static std::vector<Pend> g_results; static u64 g_call=0x9A57000000000000ull;
static int g_level=-1; static ULONGLONG g_besideAt; static u64 g_host,g_asked,g_beside; static bool g_still; static float g_spot[3];   // g_host: whose level we still have to go to after joining; g_asked: who sent the invite
static std::vector<std::pair<int,CCallbackBase*>> g_cbs;

template<class T> static Ev MakeEv(int id,const T& v){ Ev e={id}; memcpy(e.d,&v,sizeof v); return e; }
template<class T> static u64 Finish(int id,const T& v){ g_results.push_back({0,++g_call,MakeEv(id,v)}); return g_call; }
static void ToGame(int id,void* p){ auto c=g_cbs; for(auto& x:c) if(x.first==id) x.second->Run(p); }
// A call starts with the game's fixed 20-byte dial packet (built at Journey.exe+0x2b3c44). Anything else from a friend
// we are not connected to is a leftover of an ended call and must not open a session.
static bool IsDial(const void* d,size_t n){ static const u32 sig[3]={0xfa57edd1,0xe15bac40,0xbabecafe}; return n==20&&!memcmp(d,sig,sizeof sig); }

// ---- robe colours -------------------------------------------------------------
// Everybody announces a colour and a ticket. Of two with the same colour (not red) the lower ticket keeps it, the other wears red. Tickets are given in the order of
// choosing, one above the highest seen; 0 is a newcomer, who loses to everybody settled. Both sides compare the same announced numbers, so they always agree.
static int g_wish, g_colour; static u32 g_ticket; static ULONGLONG g_calm; static char g_colourFile[MAX_PATH];
static u32 NextTicket(){ u32 t=g_ticket; for(auto& m:g_members) if(m.ticket>t) t=m.ticket; return t+1; }
static bool Beats(u32 a,u64 ida,u32 b,u64 idb){ if(a==b) return ida<idb; return a&&(!b||a<b); }
static void ReadWish(){ char* n; GetModuleFileNameA(0,g_colourFile,sizeof g_colourFile); n=strrchr(g_colourFile,'\\'); if(!n){ g_colourFile[0]=0; return; } char no[4]=""; GetEnvironmentVariableA("JT_INSTANCE",no,sizeof no);
    sprintf_s(n+1,sizeof g_colourFile-(n+1-g_colourFile),"JourneyTogether\\saves\\colour%s.txt",no); FILE* f=_fsopen(g_colourFile,"r",_SH_DENYNO); if(!f) return; int c=0; if(fscanf_s(f,"%d",&c)==1&&c>0&&c<party::COLOURS) g_wish=c; fclose(f); Log("[party] robe colour %d",g_wish); }
static void KeepWish(){ FILE* f=g_colourFile[0]?_fsopen(g_colourFile,"w",_SH_DENYWR):0; if(!f){ Log("[party] the robe colour could not be kept"); return; } fprintf(f,"%d\n",g_wish); fclose(f); }

// ---- control messages between the two mods ----------------------------------
enum { cState=1, cChat=2, cBye=3 };
static void CtrlTo(u64 to,u8 type,const void* d=0,int n=0){ std::vector<u8> b(1+n); b[0]=type; if(n) memcpy(&b[1],d,n); Call<bool>(S.net,netSend,to,(const void*)b.data(),(u32)b.size(),2,CTRL); }
static void Ctrl(u8 type,const void* d=0,int n=0){ if(g_peer) CtrlTo(g_peer,type,d,n); }
static void SendState(){ u8 b[28]; b[23]=(u8)g_colour; memcpy(b+24,&g_ticket,4); b[0]=g_in; memcpy(b+1,&g_peer,8); b[9]=(u8)(g_host?-1:g_level); b[10]=g_beside?2:g_still; /* 2: on the way to somebody ourselves */ memcpy(b+11,g_spot,12); for(auto& m:g_members) CtrlTo(m.id,cState,b,28); g_beat=GetTickCount64(); }
static void Announce(){ // tell the game that the friend entered or left its room
    bool both=g_in&&g_peerIn; if(both==g_announced) return; g_announced=both; Log("[room] friend %s (me %d)",both?"entered":"left",g_in); if(!g_in) return;
    LobbyChatUpdate u={ROOM,g_peer,g_peer,(u32)(both?1:2)}; g_events.push_back(MakeEv(506,u)); }
static void EndCall(bool tell){ if(g_connected&&tell) Ctrl(cBye); g_connected=false; g_q.clear(); }
static void SetPeer(u64 p){ // the game's own link: one partner at a time
    if(p==g_peer) return;
    if(g_peer){ Log("[party] game link with %llu ends",g_peer); if(g_connected) g_hangUp=true; EndCall(true); g_peerIn=false; Announce(); }
    g_peer=p; if(p){ Log("[party] game link goes to %llu",p); if(Mate* m=Find(p)) g_peerIn=m->in; } SendState(); if(p) Announce(); }
static void PickColour(){
    bool heard=true; for(auto& m:g_members){ if(!m.heard){ heard=false; continue; }
        if(g_colour&&m.colour==g_colour&&Beats(m.ticket,m.id,g_ticket,g_self)){ Log("[party] colour %d belongs to %llu (ticket %u, mine %u)",g_colour,m.id,m.ticket,g_ticket); g_colour=0; party::Say("already wears your colour, so you wear red",m.id); SendState(); } }
    ULONGLONG now=GetTickCount64(); if(g_ticket||!heard){ g_calm=now; return; } if(now-g_calm>2000){ g_ticket=NextTicket(); SendState(); } } // known to everybody: no longer a newcomer
int party::Wish(){ return g_wish; }
int party::Colour(u64 who){ if(!g_party) return 0; if(who==g_self) return g_colour; Mate* m=Find(who); return m?m->colour:0; }
bool party::Free(int c){ if(c) for(auto& m:g_members) if(m.colour==c) return false; return c>=0&&c<COLOURS; }
bool party::Choose(int c){ if(!Free(c)) return false; if(g_wish!=c){ g_wish=c; KeepWish(); } if(g_party&&g_colour!=c){ g_colour=c; if(g_ticket) g_ticket=NextTicket(); Log("[party] I choose colour %d, ticket %u",c,g_ticket); SendState(); } return true; }
static void PickPeer(){ // everyone applies the same rule to the same announced facts, so both sides choose each other
    ULONGLONG now=GetTickCount64();
    if(g_peer){ Mate* m=Find(g_peer); if(!m){ SetPeer(0); return; }
        if(m->heard&&m->partner!=g_self&&m->partner){ if(!m->odd) m->odd=now; if(now-m->odd>3000){ m->odd=0; SetPeer(0); } } else m->odd=0; return; }
    for(auto& m:g_members) if(m.heard&&m.partner==g_self){ SetPeer(m.id); return; }
    std::vector<u64> free{g_self}; for(auto& m:g_members) if(m.heard&&!m.partner) free.push_back(m.id);
    std::sort(free.begin(),free.end()); size_t me=std::find(free.begin(),free.end(),g_self)-free.begin(), mate=me^1; if(mate<free.size()) SetPeer(free[mate]); }
static void RefreshMembers(bool quiet=false){ std::vector<u64> now; int n=g_party?Call<int>(S.mm,mmCount,g_party):0;
    for(int i=0;i<n;i++){ u64 m=0; Call<u64*>(S.mm,mmMember,&m,g_party,i); if(m&&m!=g_self) now.push_back(m); }
    for(size_t i=0;i<g_members.size();){ u64 id=g_members[i].id; if(std::find(now.begin(),now.end(),id)!=now.end()){ i++; continue; }
        Log("[party] friend %llu left",id); party::Say("left the party",id); g_members.erase(g_members.begin()+i); if(id==g_peer) SetPeer(0); Call<bool>(S.net,netClose,id); }
    bool added=false; for(u64 id:now) if(!Find(id)&&g_members.size()<LIMIT-1){ Log("[party] friend %llu is here",id); if(!quiet) party::Say("joined the party",id); g_members.push_back({id}); added=true; } if(added) SendState(); }
static void DropGameLobby(){ if(g_gameLobby){ Call<void>(S.mm,mmLeave,g_gameLobby); g_gameLobby=0; } }
static void Enter(u64 lobby){ g_party=lobby; g_colour=g_wish; g_ticket=0; g_calm=GetTickCount64(); g_peerIn=g_announced=false; g_hangUp=true; Log("[party] entered %llx",lobby); RefreshMembers(true); }

struct Result : CCallbackBase { // our own create/join requests
    int GetCallbackSizeBytes() override { return iCallback==513?sizeof(LobbyCreated):sizeof(LobbyEnter); }
    void Run(void* p) override { Run(p,false,0); }
    void Run(void* p,bool fail,u64) override {
        g_joining=false; g_hangUp=true;
        if(iCallback==513){ auto r=(LobbyCreated*)p; if(fail||r->result!=1){ Log("[party] create failed (%d)",fail?-1:r->result); party::Say("Could not create a party"); g_wantInvite=false; return; }
            Call<bool>(S.mm,mmSetData,r->lobby,KEY,VER); Enter(r->lobby); if(g_wantInvite){ g_wantInvite=false; S.invite(g_party); } }
        else { auto r=(LobbyEnter*)p; if(fail||r->response!=1){ Log("[party] join failed (%d)",fail?-1:(int)r->response); party::Say(!fail&&r->response==4?"That party is full":"Could not join the party"); return; }
            const char* v=Call<const char*>(S.mm,mmGetData,r->lobby,KEY); if(strcmp(v,VER)){ Log("[party] not a compatible party ('%s')",v); party::Say("Could not join: different mod version"); Call<void>(S.mm,mmLeave,r->lobby); return; }
            Enter(r->lobby); party::Say("You joined the party"); g_host=g_asked; if(!Find(g_host)){ g_host=0; Call<u64*>(S.mm,mmOwner,&g_host,r->lobby); } if(g_host==g_self) g_host=0; Log("[party] going to the level of %llu",g_host); } } };
static Result g_create, g_join;

struct RawCb : CCallbackBase { // everything Steam reports passes here before the game sees it
    int id, size; RawCb(int i,int s):id(i),size(s){}
    int GetCallbackSizeBytes() override { return size; }
    void Run(void* p,bool,u64) override { Run(p); }
    void Run(void* p) override { u64 who=*(u64*)p; bool on=g_party!=0;
        switch(id){
        case 333: Log("[party] invite accepted, lobby %llx",who); party::Join(who,((JoinRequested*)p)->from); return;
        case 505: if(who==g_party||on) return; break;
        case 506: if(on&&who==g_party){ RefreshMembers(); return; } if(on) return; break;
        case 507: if(on) return; break;
        case 1202: if(!on){ Call<bool>(S.net,netClose,who); return; } if(!Find(who)) RefreshMembers(); if(Find(who)){ Call<bool>(S.net,netAccept,who); SendState(); } else { Log("[party] refused stranger %llu",who); Call<bool>(S.net,netClose,who); } return;
        case 1203: if(!on) break; if(Find(who)){ Log("[party] link to friend %llu failed, retrying",who); if(who==g_peer&&g_connected){ EndCall(false); g_hangUp=true; } } return; }
        ToGame(id,p); } };

// ---- what the game calls ----------------------------------------------------
static u64 xList(Proxy* p){ if(!Busy()){ g_listVirtual=false; return Call<u64>(p->real,mmList); }
    g_listVirtual=true; u32 n=(g_peerIn&&!g_in)?1:0; Log("[room] list: %u (me %d, friend %d)",n,g_in,g_peerIn); return Finish(510,n); }
static u64* xAt(Proxy* p,u64* out,int i){ if(g_listVirtual){ *out=i==0?ROOM:0; return out; } return Call<u64*>(p->real,mmAt,out,i); }
static u64 EnterRoom(int kind){ Log("[room] %s (me %d, friend %d)",kind==513?"create":"join",g_in,g_peerIn); g_in=true; g_announced=false; SendState(); Announce();
    if(kind==513){ LobbyCreated c={1,ROOM}; return Finish(513,c); } LobbyEnter e={ROOM,0,false,1}; return Finish(504,e); }
static u64 xCreate(Proxy* p,int type,int max){ if(Busy()) return EnterRoom(513); return Call<u64>(p->real,mmCreate,type,max); }
static bool g_refused; bool party::TakeJoinRefused(){ bool r=g_refused; g_refused=false; return r; }
static u64 xJoin(Proxy* p,u64 id){ if(Busy()){ if(id==ROOM) return EnterRoom(504); Log("[room] refused public room %llx",id); g_refused=true; LobbyEnter e={id,0,false,2}; return Finish(504,e); }
    if(id==ROOM){ g_refused=true; LobbyEnter e={id,0,false,2}; return Finish(504,e); } g_gameLobby=id; return Call<u64>(p->real,mmJoin,id); }
static void xLeave(Proxy* p,u64 id){ if(id==ROOM){ Log("[room] leave (me %d, friend %d)",g_in,g_peerIn); if(g_in){ g_in=false; g_announced=false; SendState(); } return; } if(id==g_party) return; if(id==g_gameLobby) g_gameLobby=0; Call<void>(p->real,mmLeave,id); }
static int xCount(Proxy* p,u64 id){ return id==ROOM?(g_in?1:0)+(g_peerIn?1:0):Call<int>(p->real,mmCount,id); }
static u64* xMember(Proxy* p,u64* out,u64 id,int i){ if(id!=ROOM) return Call<u64*>(p->real,mmMember,out,id,i);
    u64 m[2]={0,0}; int n=0; if(g_in) m[n++]=g_self; if(g_peerIn) m[n++]=g_peer; *out=i>=0&&i<n?m[i]:0; return out; }
static bool xSetData(Proxy* p,u64 id,const char* k,const char* v){ if(id==ROOM) return true;
    if(Busy()){ Call<void>(p->real,mmLeave,id); return false; } // a public room requested just before the party began
    g_gameLobby=id; return Call<bool>(p->real,mmSetData,id,k,v); }
static const char* xGetData(Proxy* p,u64 id,const char* k){ return id==ROOM?"":Call<const char*>(p->real,mmGetData,id,k); }
static bool xType(Proxy* p,u64 id,int t){ return id==ROOM||(!g_party&&Call<bool>(p->real,mmType,id,t)); }
static bool xLimit(Proxy* p,u64 id,int n){ return id==ROOM||Call<bool>(p->real,mmLimit,id,n); }
static u64* xOwner(Proxy* p,u64* out,u64 id){ if(id==ROOM){ *out=g_self; return out; } return Call<u64*>(p->real,mmOwner,out,id); }
static void AddChat(u64 user,const void* d,int n){ g_chat.push_back({user,std::vector<u8>((const u8*)d,(const u8*)d+n)}); LobbyChatMsg m={ROOM,user,1,(u32)g_chat.size()-1}; g_events.push_back(MakeEv(507,m)); }
static bool xChat(Proxy* p,u64 id,const void* d,int n){ if(id!=ROOM) return !g_party&&Call<bool>(p->real,mmChat,id,d,n); if(!g_in||n<=0||n>1024) return false; Log("[room] say %d bytes",n); Ctrl(cChat,d,n); AddChat(g_self,d,n); return true; }
static int xChatGet(Proxy* p,u64 id,int i,u64* user,void* d,int cb,int* type){ if(id!=ROOM) return Call<int>(p->real,mmChatGet,id,i,user,d,cb,type);
    if(i<0||(size_t)i>=g_chat.size()) return 0; Msg& m=g_chat[i]; if(user)*user=m.user; if(type)*type=1; int n=(std::min)(cb,(int)m.d.size()); memcpy(d,m.d.data(),n); return n; }

static bool nSend(Proxy* p,u64 to,const void* d,u32 n,int type,int ch){
    if(!g_party) return Former(to);
    if(to!=g_peer) return false;
    if(!g_connected){ if(!IsDial(d,n)) return true; g_connected=true; Log("[party] calling friend"); }
    return Call<bool>(p->real,netSend,to,d,n,type,ch); }
static bool nAvail(Proxy* p,u32* n,int ch){ if(!g_party){ if(n) *n=0; return false; } bool a=g_connected&&!g_q.empty(); if(n)*n=a?(u32)g_q.front().size():0; return a; }
static bool nRead(Proxy* p,void* d,u32 cb,u32* n,u64* from,int ch){ if(!g_party) return false;
    if(!g_connected||g_q.empty()) return false; auto& q=g_q.front(); u32 c=(std::min)(cb,(u32)q.size()); memcpy(d,q.data(),c); if(n)*n=c; if(from)*from=g_peer; g_q.pop_front(); return true; }
static bool nAccept(Proxy* p,u64 id){ if(!g_party||id!=g_peer) return false; g_connected=true; Log("[party] answered friend"); return true; }
static bool nClose(Proxy* p,u64 id){ if(g_party&&id==g_peer){ EndCall(true); return true; } return Call<bool>(p->real,netClose,id); }
static bool nState(Proxy* p,u64 id,void* s){ if(g_party&&(id!=g_peer||!g_connected)){ memset(s,0,20); return false; } return Call<bool>(p->real,netState,id,s); }

// ---- public -----------------------------------------------------------------
static void *g_mm,*g_net;
void party::Init(const Backend& b){
    if(g_ready) return; S=b; Call<u64*>(S.user,2,&g_self); ReadWish();
    void** v; g_mm=WrapInterface(S.mm,38,&v);
    v[mmList]=(void*)xList; v[mmAt]=(void*)xAt; v[mmCreate]=(void*)xCreate; v[mmJoin]=(void*)xJoin; v[mmLeave]=(void*)xLeave; v[mmCount]=(void*)xCount; v[mmMember]=(void*)xMember;
    v[mmGetData]=(void*)xGetData; v[mmSetData]=(void*)xSetData; v[mmChat]=(void*)xChat; v[mmChatGet]=(void*)xChatGet; v[mmLimit]=(void*)xLimit; v[mmType]=(void*)xType; v[mmOwner]=(void*)xOwner;
    g_net=WrapInterface(S.net,22,&v);
    v[netSend]=(void*)nSend; v[netAvail]=(void*)nAvail; v[netRead]=(void*)nRead; v[netAccept]=(void*)nAccept; v[netClose]=(void*)nClose; v[netState]=(void*)nState;
    const int ids[][2]={{333,16},{505,24},{506,32},{507,24},{1202,8},{1203,16}};
    for(auto& i:ids) S.regCb(new RawCb(i[0],i[1]),i[0]);
    g_create.iCallback=513; g_join.iCallback=504; g_ready=true; Log("[party] ready"); }
bool party::Ready(){ return g_ready; }
void* party::Matchmaking(){ return g_mm; }
void* party::Networking(){ return g_net; }
static bool Mine(int id){ return (id>=505&&id<=507)||id==1202||id==1203; }
void party::RegisterCallback(void* c,int id){ if(!Mine(id)){ S.regCb(c,id); return; } auto cb=(CCallbackBase*)c; cb->flags|=1; cb->iCallback=id; g_cbs.push_back({id,cb}); }
void party::UnregisterCallback(void* c){ size_t n=g_cbs.size(); g_cbs.erase(std::remove_if(g_cbs.begin(),g_cbs.end(),[&](auto& x){return x.second==c;}),g_cbs.end()); if(n==g_cbs.size()) S.unregCb(c); }
void party::RegisterCallResult(void* c,u64 h){ if((h>>48)!=0x9A57){ S.regRes(c,h); return; } for(auto& p:g_results) if(p.call==h) p.cb=(CCallbackBase*)c; }
void party::UnregisterCallResult(void* c,u64 h){ if((h>>48)!=0x9A57){ S.unregRes(c,h); return; } g_results.erase(std::remove_if(g_results.begin(),g_results.end(),[&](auto& p){return p.call==h&&p.cb==c;}),g_results.end()); }
bool party::Active(){ return g_party!=0; }
int party::Limit(){ return LIMIT; }
bool party::Joining(){ return g_joining; }
int party::Members(Member* o){ int n=0; ULONGLONG now=GetTickCount64(); for(auto& m:g_members) if(n<3) o[n++]={m.id,!m.heard?0:now-m.heard<6000?1:2}; return n; }
bool party::GameConnected(){ return g_connected; }
int party::Friends(uint64_t* out){ int n=0; for(auto& m:g_members) if(m.heard) out[n++]=m.id; return n; }
uint64_t party::GamePartner(){ return g_peer; }
uint64_t party::Self(){ return g_self; }
bool party::Send(uint64_t to,const void* d,uint32_t n,bool reliable){ return g_party&&Call<bool>(S.net,netSend,to,d,n,reliable?2:0,EXTRA); }
bool party::Read(uint64_t* from,void* d,uint32_t cap,uint32_t* got){ u32 n; while(g_party&&Call<bool>(S.net,netAvail,&n,EXTRA)){ std::vector<u8> b(n?n:1); u32 g=0; *from=0;
        if(!Call<bool>(S.net,netRead,(void*)b.data(),n,&g,from,EXTRA)) return false; if(!Find(*from)||!g||g>cap) continue; memcpy(d,b.data(),g); *got=g; return true; } return false; }
bool party::StaleRoom(u64 l){ return l==ROOM?!g_in||!Busy():Busy(); }
bool party::TakeHangUp(){ bool h=g_hangUp; g_hangUp=false; return h; }
static bool AnyHeard(){ for(auto& m:g_members) if(m.heard) return true; return false; }
const wchar_t* party::Status(){ return !g_party?L"":g_members.empty()?L" \x2014 waiting for a friend":!AnyHeard()?L" \x2014 connecting\x2026":g_members.size()==3?L" \x2014 party of 4":g_members.size()==2?L" \x2014 party of 3":g_connected?L" \x2014 together with a friend":L" \x2014 friend is in the party"; }

void party::Leave(){ if(!g_party) return; Log("[party] leaving"); u64 l=g_party; SetPeer(0); g_former.clear(); for(auto& m:g_members){ Call<bool>(S.net,netClose,m.id); g_former.push_back({m.id,GetTickCount64()+10000}); } g_members.clear();
    g_host=g_beside=0; g_party=0; g_in=g_peerIn=g_announced=false; g_hangUp=true; g_events.clear(); Say("You left the party"); Call<void>(S.mm,mmLeave,l); }
void party::Invite(){ if(!g_ready||g_joining) return; if(g_party){ S.invite(g_party); return; }
    DropGameLobby(); g_joining=g_wantInvite=true; u64 h=Call<u64>(S.mm,mmCreate,1/*friends only*/,LIMIT); S.regRes(&g_create,h); }
void party::SetLevel(int l){ if(l==g_level) return; g_level=l; Log("[party] my level is %d",l); if(g_party) SendState(); }
int party::PullTo(){ if(!g_party||!g_host) return -1; Mate* m=Find(g_host); if(!m){ g_host=0; return -1; } if(!m->heard||m->level<0||m->level>7) return -1; // the host is in the menu, loading or in the credits: wait
    if(m->level==g_level){ g_beside=g_host; g_besideAt=GetTickCount64(); g_host=0; Log("[party] on the level of the host"); return -1; } return m->level; }
bool party::HostAtOpening(){ Mate* m=Find(g_host); return m&&m->level==0&&!m->walked; }
void party::SetSpot(const float* p){ bool on=p!=0; if(on) memcpy(g_spot,p,12); if(on!=g_still){ g_still=on; if(g_party) SendState(); } }
bool party::SpotOfHost(float* p){ if(!g_party||!g_beside) return false; Mate* m=Find(g_beside); if(!m){ g_beside=0; return false; } if(!m->still||GetTickCount64()-m->moved<1500||m->level<0||m->level!=g_level) return false; memcpy(p,m->spot,12); return true; }
void party::AtHost(){ g_beside=0; if(g_party) SendState(); }
uint64_t party::HostToReach(){ if(g_beside&&GetTickCount64()-g_besideAt>180000u){ /* the Summit opens with 85 s of its own, a vision lasts up to 112 */ Log("[party] no way to the host for a while"); g_beside=0; } Mate* m=Find(g_beside); return m&&GetTickCount64()-m->moved>1500&&m->level==g_level?g_beside:0; } // no surprise jump minutes later
void party::Join(u64 l,u64 host){ if(!g_ready||g_joining||!l||l==g_party) return; Leave(); g_asked=host; DropGameLobby(); g_joining=true; u64 h=Call<u64>(S.mm,mmJoin,l); S.regRes(&g_join,h); }

void party::Pump(){
    if(!g_ready) return;
    static bool cold; if(!cold){ cold=true; const char* c=strstr(GetCommandLineA(),"+connect_lobby "); // started from an invite
        if(c){ u64 l=_strtoui64(c+15,0,10); Log("[party] started by invite, lobby %llx",l); Join(l); } }
    if(g_party){
        bool coming=false; for(auto& m:g_members) if(m.onWay) coming=true; if(!g_members.empty()&&GetTickCount64()-g_beat>(coming?150u:1000u)) SendState(); // somebody on the way needs our place fresh
        u32 n;
        while(Call<bool>(S.net,netAvail,&n,CTRL)){ std::vector<u8> b(n?n:1); u64 from=0; u32 got=0; if(!Call<bool>(S.net,netRead,(void*)b.data(),n,&got,&from,CTRL)) break;
            Mate* m=Find(from); if(!m||!got) continue; if(!m->heard) Log("[party] link to friend %llu is up",from); m->heard=GetTickCount64();
            if(b[0]==cState&&got>=10){ m->in=b[1]!=0; memcpy(&m->partner,&b[2],8); int l=got>10&&b[10]<9?b[10]:-1; if(l!=m->level) m->walked=false; m->level=l; m->still=got>23&&b[11]==1; if(m->still) m->walked=true; m->onWay=got>11&&b[11]==2; if(m->onWay||m->level<0) m->moved=GetTickCount64(); if(m->still){ memcpy(m->spot,&b[12],12); for(float f:m->spot) if(!(f>-1e5f&&f<1e5f)) m->still=false; } if(got>=29){ m->colour=b[24]<COLOURS?b[24]:0; memcpy(&m->ticket,&b[25],4); } if(from==g_peer){ g_peerIn=m->in; Announce(); } }
            else if(from!=g_peer) continue;
            else if(b[0]==cChat){ if(g_in) AddChat(from,&b[1],got-1); }
            else if(b[0]==cBye&&g_connected){ Log("[party] friend hung up"); EndCall(false); g_hangUp=true; } }
        while(Call<bool>(S.net,netAvail,&n,0)){ std::vector<u8> b(n?n:1); u64 from=0; u32 got=0; if(!Call<bool>(S.net,netRead,(void*)b.data(),n,&got,&from,0)) break;
            if(from!=g_peer) continue; b.resize(got);
            if(!g_connected){ if(!IsDial(b.data(),got)) continue; g_q.clear(); g_events.push_back(MakeEv(1202,g_peer)); }
            g_q.push_back(std::move(b)); }
        PickPeer(); PickColour(); }
    std::vector<Pend> done; for(size_t i=0;i<g_results.size();) if(g_results[i].cb){ done.push_back(g_results[i]); g_results.erase(g_results.begin()+i); } else i++;
    for(auto& p:done) p.cb->Run(p.ev.d,false,p.call);
    if(done.empty()) while(!g_events.empty()){ Ev e=g_events.front(); g_events.pop_front(); ToGame(e.id,e.d); }
}
