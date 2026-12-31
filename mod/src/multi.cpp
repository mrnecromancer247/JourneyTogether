#include <string>
// Players beyond the game's own pair. The game keeps one remote player inside PlayerBarn ("barn"), and its code finds that
// player by fixed offsets from the barn. Every extra player gets a shadow barn of the same layout whose remote half is a
// real Dude made by the game's constructor, so the game's own receive/smooth/update code works on it unchanged.
#include "local_steam.h"
#include "party.h"
#include "multi.h"
#include "menu.h"
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <map>
#include <list>
#include <ppl.h>
#include <algorithm>
#include <d3d11.h>
#include <d3d10.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static u8* B; static bool g_loaded; static int g_watch; // g_watch: frames left to check memory after somebody appeared (tests only)
#define POINT(w) do{ if(g_watch>0) multi::GuardPoint(w); }while(0)

static u8* g_game; static ULONGLONG g_seated;
static const int BARN=0x28dd0, LOCAL=0xB0, REMOTE=0x146F0, N=3;
bool g_oldGlow=false; // console "@oldglow": the orange band in the glow of coloured robes is left as the game painted it, for comparing
bool g_oldPose=false; // console "@oldpose": the game's own way, for comparing
bool g_oldRelay=false,g_anew=false; // console "@oldrelay": pass on shared variables and share out the creatures as before the fix; "@again": all extra travellers appear anew
struct Slot { u8 *sh, *d; u64 who; u16 seq; bool have, shown, sang; int singing; ULONGLONG last, recount; u32 stale; }; static Slot g_s[N];
template<class R,class... A> static R Fn(u32 rva,A... a){ return ((R(*)(A...))(B+rva))(a...); }
static u8* P(u8* o,int at){ return *(u8**)(o+at); }

static u8* g_near; static int g_nearUsed;
static u8* Near(){ if(!g_near) for(u8* p=B-0x10000;p>B-0x40000000&&!g_near;p-=0x10000) g_near=(u8*)VirtualAlloc(p,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE); return g_near; }
static void Jump(u8* t,void* to){ t[0]=0xFF; t[1]=0x25; *(u32*)(t+2)=0; memcpy(t+6,&to,8); }
static bool Redirect(u32 site,u32 target,void* hook){ // replace the target of one call instruction
    u8* s=B+site; if(s[0]!=0xE8||s+5+*(int*)(s+1)!=B+target||!Near()){ Log("[multi] unexpected code at %x",site); return false; }
    u8* t=g_near+g_nearUsed; g_nearUsed+=16; Jump(t,hook);
    DWORD o; VirtualProtect(s,5,PAGE_EXECUTE_READWRITE,&o); *(int*)(s+1)=(int)(t-(s+5)); VirtualProtect(s,5,o,&o); FlushInstructionCache(GetCurrentProcess(),s,5); return true; }
static bool Replace(u32 rva,const u8* want,int n,void* with){ // replace a whole function
    u8* s=B+rva; if(memcmp(s,want,n)){ Log("[multi] unexpected code at %x",rva); return false; }
    DWORD o; VirtualProtect(s,14,PAGE_EXECUTE_READWRITE,&o); Jump(s,with); VirtualProtect(s,14,o,&o); FlushInstructionCache(GetCurrentProcess(),s,14); return true; }

// The game's compiler knows which registers a small function leaves alone and keeps values in them across the call (regcheck.py finds such
// callers). A C++ hook for such a function goes through this stub, which gives every register back except the result.
static void* Keeping(void* hook){
    if(!Near()) return hook; static int used; u8 *t=g_near+2112+used,*c=t; auto put=[&](std::initializer_list<int> b){ for(int x:b) *c++=(u8)x; };
    put({0x51,0x52,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53, 0x48,0x81,0xEC,0x88,0,0,0}); // push rcx,rdx,r8..r11; sub rsp,88h
    for(int i=0;i<6;i++) put({0x0F,0x29,0x44|i<<3,0x24,0x20+i*16});                       // movaps [rsp+20h+i*16],xmm(i)
    put({0x48,0xB8}); memcpy(c,&hook,8); c+=8; put({0xFF,0xD0});                          // mov rax,hook; call rax
    for(int i=0;i<6;i++) put({0x0F,0x28,0x44|i<<3,0x24,0x20+i*16});
    put({0x48,0x81,0xC4,0x88,0,0,0, 0x41,0x5B,0x41,0x5A,0x41,0x59,0x41,0x58,0x5A,0x59,0xC3}); used+=(int)((c-t+15)&~15); return t; }

// ---- messages: the game's own bit stream and serializers, our own channel ------
struct Stream { int bit, pad; u8 *cur, *start; u32 size, write; int b2, p2; u8 *c2, *s2; u32 z2, w2; };
static Stream Open(u8* buf,u32 n,bool write){ Stream s={0,0,buf,buf,n,(u32)write,0,0,0,0,0,1}; return s; }
static u32 Used(const Stream& s){ return (u32)(s.cur-s.start)+(s.bit>0); }
enum { mState=1, mVars=2, mTrigger=3, mSong=4, mAim=5, mSat=6, mLeave=7, mDrop=8, mShown=9, mFound=10, mCloth=11, mFade=12, mCry=13, mFish=14, mPush=15 };
static void PushIn(u64 from,const u8* p);
#pragma pack(push,1)
struct Head { u8 type, epoch; u16 seq; int level; };
#pragma pack(pop)
static bool Linked(u8* barn,u64 who){ return who==party::GamePartner()&&party::GameConnected()&&(barn[0xa2]||barn[0xa4]); } // shown by the game itself
static Head MakeHead(u8 type,u8* game){ static u16 seq; Head h={type,P(game,0x260)[0x2010],seq++,*(int*)(P(game,0x1e0)+0x14)}; return h; }
static void ToExtras(u8* game,const void* d,u32 n){ u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) if(!Linked(P(game,0x1e0),f[i])) party::Send(f[i],d,n,true); }

// Shared world: numbered variables with a "changed here" mark. The game sends them to its one partner and clears the mark;
// we look just before that and pass the changes to everybody else.
// Some variables (places of creatures) keep two values: their own, which is written, and the received one. Whoever passes on what came from
// somebody else must repeat the received bytes ("last"): writing the variable gave the own value, never set here, and the guardian flew off to 0,0,0.
struct Var { std::vector<u8> sent, last; bool changed, pending; }; static std::vector<Var> g_vars; static int g_varLevel=-1; static u8 g_varEpoch;
static u8* VarAt(u8* vb,u32 i){ return *(u8**)(vb+8+i*32); }
static bool VarIo(u8* v,Stream* s){ return ((bool(*)(void*,Stream*))(*(void***)v)[1])(v,s); }
static u32 VarBytes(u8* v,u8* out){ memset(out,0,256); Stream s=Open(out,256,true); VarIo(v,&s); return Used(s); }
static bool NotMine(u8* var), Mine(u8* var);
static void SendVars(u8* game,u64 only,bool all){
    u8* vb=P(game,0x260); std::vector<u8> m(sizeof(Head)); Head h=MakeHead(mVars,game); memcpy(&m[0],&h,sizeof h);
    auto flush=[&]{ if(m.size()>sizeof h){ if(only) party::Send(only,&m[0],(u32)m.size(),true); else ToExtras(game,&m[0],(u32)m.size()); } m.resize(sizeof h); };
    for(u32 i=0;i<g_vars.size();i++){ Var& v=g_vars[i]; if(!(all?v.changed:v.pending)) continue; if(!all) v.pending=false; if(all&&!g_oldRelay&&NotMine(VarAt(vb,i))) continue; u8* a=VarAt(vb,i); if(all&&!g_oldRelay&&v.last.empty()&&*(u8**)a==B+0x66d2b8&&!*(u64*)(a+0x20)&&!*(u32*)(a+0x28)) continue; /* never set here */ u8 b[256]; u32 n=VarBytes(a,b); if(all&&!g_oldRelay&&!v.last.empty()){ n=(u32)v.last.size(); memcpy(b,v.last.data(),n); } if(n>250) continue;
        if(m.size()+n+3>1000) flush(); m.push_back((u8)i); m.push_back((u8)(i>>8)); m.push_back((u8)n); m.insert(m.end(),b,b+n); } flush(); }
// That first exchange inside a pair of two followers brings places nobody set. So what the leader of the creatures said last is taken once more every second.
static bool LedByMate();
static void HearAgain(u8* game){
    static ULONGLONG at; if(g_oldRelay||GetTickCount64()-at<1000) return; at=GetTickCount64(); u8* vb=P(game,0x260); bool mate=LedByMate();
    for(u32 i=0;i<g_vars.size();i++){ u8* v=VarAt(vb,i); std::vector<u8>& l=g_vars[i].last; if(l.empty()||!NotMine(v)) continue; if(mate){ l.clear(); continue; } // the game itself brings me the leader's words, "last" is out of date
        u8 b[256+16]={}; memcpy(b,l.data(),l.size()); u8 dirty=v[8]; Stream s=Open(b,256,false); VarIo(v,&s); v[8]=dirty; } }
// The game numbers the packets of a pair by frame, 16 bits. A variable that did not come by that way for 32767 frames (9 minutes) looks newer than any packet
// and is refused for 9 more. In a party the leader's words come over the mod's channel, so the numbers stood still, and the creatures froze once the pair was left alone.
static void KeepFresh(u8* game){
    if(!P(game,0x1e0)[0xa2]) return; u8* vb=P(game,0x260); u32 n=*(u32*)(vb+0x2008); u16 now=*(u16*)(vb+0x200e); if(n>256||vb[0x2012]) return;
    for(u32 i=0;i<n;i++){ u16& e=*(u16*)(vb+0x10+i*32); if((u16)(now-e)>0x4000&&(u16)(e-now)>0x100) e=(u16)(now-0x4000); } }
// The level gives some creatures to the guest of a pair (clientSimulate, creature+0x1258): the second big carpet at the end of the Desert carries the guest, the first one
// the host. Those stay with the guest. Which variable is whose: it lies in the memory block that a field of its level element points to, and the element has a list of creatures.
static std::vector<u8*> g_guestVars;
static void GuestVars(u8* game){
    static ULONGLONG at,since; static u8 epoch; static int lv=-1; ULONGLONG now=GetTickCount64(); if(lv!=g_varLevel||epoch!=g_varEpoch){ lv=g_varLevel; epoch=g_varEpoch; since=now; at=0; g_guestVars.clear(); } if(now-since>15000||now-at<2000) return; at=now;
    HANDLE me=GetCurrentProcess(); auto get=[&](void* a,void* b,u32 n){ SIZE_T k=0; return a&&ReadProcessMemory(me,a,b,n,&k)&&k==n; };
    u8 *tb=P(game,0x258),*vb=P(game,0x260); u32 ne=*(u32*)(tb+0x4008); if(ne>0x800) return; std::vector<std::pair<u8*,u8*>> block; // where it begins, the element
    for(u32 i=0;i<ne;i++){ u8* e=*(u8**)(tb+8+(u64)i*8); u8* f[32]; if(!e) continue; block.push_back(std::make_pair(e,e)); if(get(e+0x48,f,sizeof f)) for(u8* q:f) if(q) block.push_back(std::make_pair(q,e)); }
    std::sort(block.begin(),block.end()); g_guestVars.clear();
    for(u32 i=0;i<g_vars.size();i++){ u8* v=VarAt(vb,i); auto b=std::upper_bound(block.begin(),block.end(),std::make_pair(v,(u8*)~0ull)); if(b==block.begin()) continue; u8 *l=0,*c=0,*t=0,*d[3]; u8 guest=0; if(!get((--b)->second+0x48,&l,8)||!get(l,d,24)||!d[2]||(u64)d[2]>64) continue;
        if(get(d[1],&c,8)&&get(c,&t,8)&&t==B+0x5ce668&&get(c+0x1258,&guest,1)&&guest) g_guestVars.push_back(v); }
    static size_t was=~0ull; if(was!=g_guestVars.size()) Log("[multi] %u shared variables belong to creatures of the guest",(u32)(was=g_guestVars.size())); }
static void ScanVars(u8* game){
    u8* vb=P(game,0x260); u32 n=*(u32*)(vb+0x2008); int lv=*(int*)(P(game,0x1e0)+0x14); if(n>256) return; u8 b[256];
    if(lv!=g_varLevel||vb[0x2010]!=g_varEpoch||n!=g_vars.size()){ g_varLevel=lv; g_varEpoch=vb[0x2010]; g_vars.assign(n,Var()); for(u32 i=0;i<n;i++){ u32 k=VarBytes(VarAt(vb,i),b); g_vars[i].sent.assign(b,b+k); } Log("[multi] level %d epoch %d: %u shared variables",lv,g_varEpoch,n); return; }
    for(u32 i=0;i<n;i++){ u8* v=VarAt(vb,i); if(!v[8]) continue; if(NotMine(v)){ if(P(game,0x1e0)[0xa2]) v[8]=0; continue; } /* a pair is made only when both have sent everything once: until then leave the mark */ u32 k=VarBytes(v,b); Var& c=g_vars[i]; if(k==c.sent.size()&&!memcmp(b,c.sent.data(),k)) continue; c.sent.assign(b,b+k); c.last=c.sent; c.changed=c.pending=true; }
    HearAgain(game); static ULONGLONG last; if(GetTickCount64()-last>=50){ last=GetTickCount64(); SendVars(game,0,false); } }
static void TakeVars(u8* game,const u8* p,const u8* e){
    u8* vb=P(game,0x260); while(p+3<=e){ u32 i=p[0]|p[1]<<8,n=p[2]; p+=3; if(p+n>e||i>=g_vars.size()) return; if(!g_oldRelay&&Mine(VarAt(vb,i))){ p+=n; continue; } u8 b[256+16]={}; memcpy(b,p,n); g_vars[i].last.assign(p,p+n); p+=n;
        u8* v=VarAt(vb,i); u8 dirty=v[8]; Stream s=Open(b,256,false); VarIo(v,&s); v[8]=dirty; u8 now[256]; u32 k=VarBytes(v,now); g_vars[i].sent.assign(now,now+k); g_vars[i].changed=true; } }
static void SendTrigger(u8* trig,u8* game){ // replaces 0x155710: tell the others that a level event started here
    u8* m=P(game,0x180); if(m[0x11db4]){ u64 ev[3]={1,*(u16*)(trig+0x10),0}; Fn<bool>(0x10ba80,m+0x4870,(void*)ev); }
    if(!g_loaded) return; struct { Head h; u16 i; } t; t.h=MakeHead(mTrigger,game); t.i=*(u16*)(trig+0x10); ToExtras(game,&t,sizeof(Head)+2); }

static void SatIn(u8* game,u64 who,int sat); static void LeaveIn(u8* game,u64 who,const u8* p);
static Slot* SlotOf(u64 who){ for(auto& s:g_s) if(s.who==who) return &s; return 0; }
static void AssignSlots(u8* barn){
    u64 f[3]; int n=party::Friends(f); auto want=[&](u64 w){ for(int i=0;i<n;i++) if(f[i]==w) return !Linked(barn,w); return false; };
    for(auto& s:g_s) if(s.who&&!want(s.who)){ Log("[multi] slot %d released",(int)(&s-g_s)); s.who=0; s.have=false; }
    for(int i=0;i<n;i++) if(want(f[i])&&!SlotOf(f[i])) if(Slot* s=SlotOf(0)){ s->who=f[i]; s->have=false; s->last=0; Log("[multi] slot %d for %llu",(int)(s-g_s),f[i]); } }
// Songs. ShoutBarn (game+0x1b8) holds up to 16, 0x70 bytes each from +0x10: position, radius +0x30, length +0x34, "mine" +0x3c,
// "partner's" +0x3d, number +0x40, in use +0x58. Level elements and the touch code only ask whether a point is inside a song of
// one of the two kinds, so songs of extra players are added as "partner's"; we remember whose they are, as a song follows its singer.
struct Tune { float pos[4], vel[4], radius, length; u32 sound; u8 mine, theirs, r[2]; u32 number; float age, x[2]; }; static struct { Slot* by; u32 number; } g_song[16];
static void SongOut(u8* songs,const Tune* t,u8* mm,u8 net){ // I sing: the game tells its partner, we tell the others
    Fn<void>(0x13fbb0,songs,t,mm,net); if(!g_loaded||!g_game||!party::Active()) return;
    struct { Head h; float f[10]; u32 sound; } m; m.h=MakeHead(mSong,g_game); memcpy(m.f,t,sizeof m.f); m.sound=t->sound; ToExtras(g_game,&m,sizeof(Head)+44); }
// The call of a creature (it charges the scarf): only the copy that leads the creature starts it, and the game tells its one partner.
static bool PartyHost(u8* barn);
static void CryOut(u8* songs,const Tune* t,u8* mm,u8 net){
    Fn<void>(0x13fbb0,songs,t,mm,net); if(!net||g_oldRelay||!g_loaded||!g_game||!party::Active()||!PartyHost(P(g_game,0x1e0))) return;
    struct { Head h; float f[10]; u32 sound; } m; m.h=MakeHead(mCry,g_game); memcpy(m.f,t,sizeof m.f); m.sound=t->sound; ToExtras(g_game,&m,sizeof(Head)+44); }
static void SongIn(u8* game,Slot* by,const u8* p){ // by nobody: a creature
    Tune t={}; memcpy(&t,p,40); memcpy(&t.sound,p+40,4); t.theirs=by!=0; for(float f:t.pos) if(!(f>-1e6f&&f<1e6f)) return; if(!(t.radius>0&&t.radius<1000&&t.length>0&&t.length<60)||t.sound>=4096) return;
    u8* songs=P(game,0x1b8); int i=0; while(i<16&&songs[0x68+i*0x70]) i++; if(i==16) return; g_song[i].by=by; g_song[i].number=*(u32*)(songs+0x714); Fn<void>(0x13fbb0,songs,(const Tune*)&t,(void*)P(game,0x180),(u8)0); }
static void SongUpdate(u8* song,float dt,u8* barn,void* cam,u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 x,u64 y){ // y: the songs; let a song follow its own singer
    int i=g_game?(int)((song-0x10-P(g_game,0x1b8))/0x70):-1; Slot* s=i>=0&&i<16&&song[0x3d]&&g_song[i].by&&g_song[i].number==*(u32*)(song+0x40)?g_song[i].by:0;
    if(s){ if(!s->shown){ song[0x58]=0; return; } u8* sh=s->sh; memcpy(sh+0xc0,barn+0xc0,0x40); *(float*)(sh+0x1520)=*(float*)(barn+0x1520); *(float*)(sh+0x1f14)=*(float*)(barn+0x1f14); *(int*)(sh+0x14)=*(int*)(barn+0x14); barn=sh; }
    if(g_game&&i>=0&&i<16&&song[0x3d]){ h=1; for(int j=0;j<16;j++){ u8* o=P(g_game,0x1b8)+0x10+j*0x70; u32 no=*(u32*)(o+0x40); // the big sign above the head: the game gives it
        if(o[0x58]&&o[0x3d]&&no>*(u32*)(song+0x40)&&(g_song[j].number==no?g_song[j].by:0)==s) h=0; } } // to the newest song of "the partner" only; here everybody's own newest song gets it
    Fn<void>(0x13e6b0,song,dt,barn,cam,a,b,c,d,e,f,g,h,x,y); if(!s) return; s->sang=true; if(h) s->singing=song[0x58]?2:0; }
static void SignOff(){ // the sign above a singer is only moved and faded while the song lives; when a song ends early it stayed hanging, bright and small
    for(auto& s:g_s) if(s.d&&s.sang){ if(s.shown&&s.singing>0){ s.singing--; continue; } s.sang=false; u8* o=P(s.d,0x2240); if(!o) continue; __declspec(align(16)) float none[4]={0,0,0,0};
        float* v=Fn<float*>(0x9eed0,(void*)o,(const char*)(B+0x5cf750),0,(void*)none); if(v) memset(v,0,32); } } // "alpha": now and wanted
// The game brings its partner in once per call (+0xa2). If that is lost on one side the pair stays half made through all levels: the other copy
// takes me for shown and sends me nothing more, and I see nobody. So both tell each other; who lags behind for three seconds does what 0x155b5c does.
static void FishIn(u8* game,u64 from,const u8* p);
static void HalfIn(u8* barn,bool shows){
    static ULONGLONG since,last; ULONGLONG now=GetTickCount64(); if(now-last>2000) since=0; last=now; if(!shows||!party::GameConnected()||barn[0xa2]||barn[0xa4]){ since=0; return; }
    if(!since) since=now; else if(now-since>3000){ since=0; barn[0xa1]=1; barn[0xa2]=1; Log("[multi] partner was missing here only, brought in"); } }
static void SymbolIn(u8* game,const u8* p); static void FoundIn(u8* game,u64 who,u32 id); static void ClothIn(u8* game,u32 i,u64 from); static void ClothForget(); static void ThawIn(u8* game,const u8* p,const u8* e); static void ShareThaw(u8* game); static void FadeIn(u8* game,const u8* p,const u8* e); static void AimIn(u32 attack,u64 who); static void HitIn(u32 attack,u64 who); static const u32 HIT=0x80000000,RIDE=0x40000000; static void LiftIn(u32 id,u64 who);
// Some events are played only on the partner's copy and take the partner's figure over ("the other one sits at the altar now, lead them there").
// When such an event comes from somebody of another pair, it would take over the wrong traveller: ours. Extra travellers just follow the network.
static bool AboutPartner(u8* t){
    if(*(u8**)t!=B+0x65b4a0||!t[0x5a]) return false; u8* list=P(t,0x48); if(!list) return false; u8** e=(u8**)P(list,8); u64 n=*(u64*)(list+0x10);
    for(u64 i=0;i<n&&i<64;i++){ u8* x=e[i]?Fn<u8*>(0xc2bd0,(void*)e[i]):0; if(x&&*(u8**)x==B+0x6615e8) return true; } return false; }
static void Receive(u8* game){
    u8* barn=P(game,0x1e0); u8 b[1200]; u64 from; u32 n;
    while(party::Read(&from,b,sizeof b,&n)){ if(n<sizeof(Head)) continue; Head h; memcpy(&h,b,sizeof h); u8* p=b+sizeof h; bool here=h.level==*(int*)(barn+0x14)&&h.epoch==P(game,0x260)[0x2010];
        if(h.type==mState){ Slot* s=SlotOf(from); if(!s||!s->sh||(s->have&&(short)(h.seq-s->seq)<=0&&GetTickCount64()-s->last<2000)) continue; /* 2 s of silence: they may have started the game anew and count from 0 */ u8 t[1264]={}; memcpy(t,p,n-sizeof h); Stream st=Open(t,(u32)(n-sizeof h),false);
            Fn<bool>(0x117600,s->sh+0x60,&st); Fn<bool>(0xa1660,s->sh+0x28d30,&st); *(int*)(s->sh+0x64)=h.level; s->seq=h.seq; s->have=true; s->last=GetTickCount64(); *(float*)(s->sh+0x28dc4)=0; }
        else if(h.type==mVars){ if(here&&g_vars.size()&&g_varLevel==h.level) TakeVars(game,p,b+n); }
        else if(h.type==mAim&&here&&n==sizeof h+12){ u32 id=*(u32*)p; u64 who=*(u64*)(p+4); if(id&HIT) HitIn(id&~HIT,who); else if(id&RIDE) LiftIn(id&~RIDE,who); else AimIn(id,who); }
        else if(h.type==mShown&&here&&n==sizeof h+1&&from==party::GamePartner()) HalfIn(barn,p[0]!=0);
        else if(h.type==mDrop&&here&&n==sizeof h+12) SymbolIn(game,p);
        else if(h.type==mCloth&&here&&n==sizeof h+2) ClothIn(game,*(u16*)p,from);
        else if(h.type==mCloth&&here&&n>=sizeof h+4) ThawIn(game,p,b+n);
        else if(h.type==mFade&&h.level==*(int*)(barn+0x14)&&n>=sizeof h+2) FadeIn(game,p,b+n);
        else if(h.type==mFound&&here&&n==sizeof h+4) FoundIn(game,from,*(u32*)p);
        else if(h.type==mSat&&n==sizeof h+1) SatIn(game,from,h.level==*(int*)(barn+0x14)?p[0]:0);
        else if(h.type==mLeave&&n==sizeof h+10&&h.level==*(int*)(barn+0x14)) LeaveIn(game,from,p);
        else if(h.type==mFish&&here&&n==sizeof h+57) FishIn(game,from,p);
        else if(h.type==mPush&&here&&n==sizeof h+8) PushIn(from,p);
        else if(h.type==mCry&&here&&n==sizeof h+44) SongIn(game,0,p);
        else if(h.type==mSong&&here&&n==sizeof h+44){ Slot* s=SlotOf(from); if(s&&s->shown) SongIn(game,s,p); }
        else if(h.type==mTrigger&&here&&n>=sizeof h+2){ u32 i=*(u16*)p; u8* tb=P(game,0x258); if(i<*(u32*)(tb+0x4008)){ u8* t=*(u8**)(tb+8+i*8); bool skip=t&&AboutPartner(t); Log("[multi] event %u from %llu%s",i,from,skip?", about another pair":""); if(t&&!skip) ((void(*)(void*))(*(void***)t)[15])(t); } } } }
// The game's farewell scene (RemoteDisconnectModule): a partner who has gone sits down and fades, and until that ends the
// game looks for nobody else. In a party the ghost is taken away at once, so the scene could never end: skip it.
static void FarewellStart(u8* m,u8* game){ if(party::Active()) return; Fn<void>(0x21d980,m,game); }
static void FarewellUpdate(u8* m,u8* game){ if(m[0x14]&&party::Active()){ Log("[multi] farewell scene skipped"); m[0x14]=0; P(game,0x1e0)[0xa3]=0; return; } Fn<void>(0x21d9c0,m,game); }
// One-off movements (sitting down, looking back, waiting) travel as "number of the movement and a count" in dude +0x78 and stay there for
// good. Whoever appears on another screen starts by playing the last one again, and a fresh traveller says number 0, which is "stand and
// wait": they slid along with still legs for up to ten seconds after a level start or a vision. So before anything was done, and a second
// after a movement is over, the number becomes 0x29a, the game's own "none".
static void ForgetPose(u8* me){
    static u32 was; static ULONGLONG when; u32& v=*(u32*)(me+0x78); ULONGLONG now=GetTickCount64(); if(v!=was){ was=v; when=now; } if(g_oldPose) return;
    if(me[0x56]&&(v>>16==0x29a||!(v&0xffff))){ bool plays=false; for(int i=0;i<16;i++) plays|=me[0xa390+0x64a8+0x28*i+0x25]!=0; if(!plays) me[0x56]=0; } if(v>>16==0x29a) return;
    if(v&0xffff){ for(int i=0;i<16;i++) if(me[0xa390+0x64a8+0x28*i+0x25]) return; if(now-when<=1000) return; } was=v=(v&0xffff)|0x29a<<16; }
// The count starts anew with every level, but others may still remember the old one and would leave out the first movements there.
// What was received last on the old level is still there on the new one, and there it looks new: who sat before the change sat down again and slid along like that,
// for "none" does not end a sitting. So for half a minute a movement that is the very one from before the change counts as "none". And +0x56, "was sitting"
// (0xa64a6: sits down again when nothing plays), is kept at 0 until the first movement of the new level, also in the state as received (got is its +0x78), which the game copies
// over the partner every frame. The first state sent from a new level still has the mark (ForgetPose).
// Only for those who were on the old level with me: a friend who sits on the level I am coming to (I return after a crash) really sits.
static u32 g_stale; static ULONGLONG g_newLevel, g_visionDone;
// After a vision the received "stand up" (0x96) is not played and the friend stays seated on the other screen until their next movement, 20 s and more.
// Who says they are not sitting (received +0x56 is 0, movement "stand up" or "none") but still sits here for 0.3 s is stood up.
static void StandUp(u8* d,u32 got,bool sits){
    static std::map<u8*,ULONGLONG> since; u8* moves=d+0xa390; const char* pose=0; if(!g_oldPose&&!sits&&(got>>16==0x96||got>>16==0x29a)) pose=Fn<const char*>(0xaedd0,moves);
    if(!pose||strcmp(pose,"Med")){ since.erase(d); return; } ULONGLONG now=GetTickCount64(); auto& t=since[d]; if(!t){ t=now; return; } if(now<t+300) return;
    t=now+1500; Fn<void>(0xae650,moves); Fn<void>(0xaea60,moves,(const char*)"StopMed"); Log("[multi] a friend stood up long ago: stands up here too"); }
static void Recount(u8* d,u32& got,ULONGLONG& since,u32& stale){
    if(stale&&!g_oldPose){ if(GetTickCount64()-g_newLevel>30000) stale=0; else { if(got==stale) got=(got&0xffff)|0x29a<<16; if(got>>16!=0x29a&&got>>16) stale=0; else d[0x56]=((u8*)&got)[0x56-0x78]=0; } }
    StandUp(d,got,((u8*)&got)[0x56-0x78]!=0);
    u16& seen=*(u16*)(d+0x10ac2); u16 c=(u16)got; if(g_oldPose||seen==0xffff||c>=seen){ since=0; return; } ULONGLONG now=GetTickCount64();
    if(!since) since=now; else if(now-since>200){ seen=c?c-1:0; since=0; } } // not at once: a late packet may bring an older count for a moment
static void SeatFrame(u8* game);
// Thrown back: how hard a traveller is pushed against their will (+0x1c28, 0..1, the movement "PushBack") is worked out from the forces on their own computer. The others get places only, so there
// it was always 0, and a gust on the Mountain made friends glide back with walking legs (the user, 2026-12-31). The owner tells both numbers: the push and the flight that follows it (+0x143a0, "Boost").
struct Thrown { u64 who; float push,boost; ULONGLONG when; }; static Thrown g_thrown[N+1]; static ULONGLONG g_pushed; static const bool g_oldPush=getenv("JT_OLDPUSH")!=0;
static u64 OwnerOf(u8* d,u8* barn){ if(d==barn+REMOTE) return party::GamePartner(); for(auto& s:g_s) if(s.d==d) return s.who; return 0; }
static void Pushed(u8* d,float dt){
    Fn<void>(0x23f1a0,d,dt); if(!g_loaded||!g_game||g_oldPush) return; u8* barn=P(g_game,0x1e0); if(d==barn+LOCAL) return; u64 who=OwnerOf(d,barn); if(!who) return;
    for(auto& t:g_thrown) if(t.who==who&&GetTickCount64()-t.when<400){ *(float*)(d+0x1c28)=t.push; *(float*)(d+0x143a0)=t.boost; return; } }
static void PushOut(u8* game,u8* barn){ // while it lasts and a second longer, so that the end arrives too
    float push=*(float*)(barn+LOCAL+0x1c28),boost=*(float*)(barn+LOCAL+0x143a0); ULONGLONG now=GetTickCount64(); if(push>.02f) g_pushed=now; else if(now-g_pushed>(boost>.02f?3000:1000)) return;
    u8 b[sizeof(Head)+8]; Head h=MakeHead(mPush,game); memcpy(b,&h,sizeof h); memcpy(b+sizeof h,&push,4); memcpy(b+sizeof h+4,&boost,4); u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) party::Send(f[i],b,sizeof b,false); }
static void PushIn(u64 from,const u8* p){
    float v[2]; memcpy(v,p,8); for(float x:v) if(!(x>=0&&x<=1)) return; Thrown* t=0; for(auto& x:g_thrown) if(x.who==from) t=&x; if(!t) for(auto& x:g_thrown) if(!t||x.when<t->when) t=&x;
    t->who=from; t->push=v[0]; t->boost=v[1]; t->when=GetTickCount64(); }
static void NetFrame(u8* game){ double t0=menu::Clock(); g_game=game; SeatFrame(game); // just before the game's own network frame
    u8* barn=P(game,0x1e0); if(g_loaded) ForgetPose(barn+LOCAL);
    // After a partner has gone the game keeps showing them for about ten seconds; take the ghost away at once.
    if(g_loaded&&party::Active()&&!party::GameConnected()&&(barn[0xa2]||barn[0xa4])){ static ULONGLONG told; if(GetTickCount64()-told>1000) Log("[multi] old partner removed"); told=GetTickCount64(); barn[0xa2]=barn[0xa4]=0; }
    if(g_loaded&&party::Active()){ AssignSlots(barn); KeepFresh(game); ScanVars(game); GuestVars(game); ShareThaw(game); Receive(game);
        static ULONGLONG told; u64 mate=party::GamePartner(); if(mate&&party::GameConnected()&&GetTickCount64()-told>300){ told=GetTickCount64(); u8 b[sizeof(Head)+1]; Head h=MakeHead(mShown,game); memcpy(b,&h,sizeof h); b[sizeof h]=barn[0xa2]!=0; party::Send(mate,b,sizeof b,false); }
        static u32 k; u64 f[3]; int c=party::Friends(f); if(c&&(k++&1)==0){ u8 b[600]={}; Head h=MakeHead(mState,game); memcpy(b,&h,sizeof h); Stream s=Open(b+sizeof h,512,true);
            Fn<bool>(0x117600,barn+0x10,&s); Fn<bool>(0xa1660,barn+0xc0,&s); for(int i=0;i<c;i++) if(!Linked(barn,f[i])) party::Send(f[i],b,sizeof h+Used(s),false); PushOut(game,barn); } }
    else { for(auto& s:g_s) s.who=0; u64 from; u32 n; u8 b[1200]; while(party::Read(&from,b,sizeof b,&n)); }
    double t1=menu::Clock(); menu::g_modMs+=t1-t0; POINT("before net"); Fn<void>(0xde050,game); POINT("after net"); menu::g_netMs+=menu::Clock()-t1; }

// Characters add glow shapes to ten lists of fixed size. The sizes come from a table (0x5c3c48) that the game also uses to
// size its GPU buffers, so the table is raised for five characters and the lists get larger storage of our own.
static u32* Caps(){ return (u32*)(B+0x5c3c48); }
// The game's Lua memory has only 16 blocks of 8 KB; now and then all are taken while the game starts and it stops on an assertion.
static void RaiseLua(){ u32* t=(u32*)(B+0x5c3938); if(t[0]!=16||t[1]!=8192||t[2]!=16||t[3]!=16384){ Log("[multi] unexpected Lua pool table"); return; } DWORD o; VirtualProtect(t,16,PAGE_READWRITE,&o); t[0]=64; t[2]=32; VirtualProtect(t,16,o,&o); }
static u8* Shells(u8* o,int k){ return o+0xb310+k*0x5c8; }
static void RaiseCaps(){ DWORD o; VirtualProtect(Caps(),40,PAGE_READWRITE,&o); for(int k=0;k<10;k++) if(Caps()[k]<=48) Caps()[k]=Caps()[k]*5/2; VirtualProtect(Caps(),40,o,&o); }
// Robes and scarves of the others are drawn from two buffers sized for one character (elements 4 and 5 of the table at
// 0x5c3808). The game fills them without a bounds check, so three others wrote past the end.
static void RaiseCloth(){ u32* t=(u32*)(B+0x5c3808); if(t[4]!=0x280||t[5]!=0x200) return; DWORD o; VirtualProtect(t+4,8,PAGE_READWRITE,&o); t[4]*=4; t[5]*=4; VirtualProtect(t+4,8,o,&o); }
// Shapes are added in two places (0x10f0a0, 0x244e40) and the second one never looks at the size, so the storage has plenty of room
// and Glow() cuts the lists down to what the GPU buffers hold.
static void MoveShells(u8* glow){ static u8* mine[10]; const u32 room=2048; for(int k=0;k<10;k++){ u8* l=Shells(glow,k); u8* old=*(u8**)l; if(old==mine[k]) continue; u32 n=*(u32*)(l+8);
    Log("[multi] glow list %d gets more room (%u in use)",k,n); u8* m=(u8*)_aligned_malloc(room*64,64); memset(m,0,room*64); if(old&&n<=Caps()[k]) memcpy(m,old,n*64); else *(u32*)(l+8)=0; *(u8**)l=mine[k]=m; } }
// The list of robe points that push sand and cloth holds 80 entries, about 24 per character, and is not checked either.
// Extra players write into a copy; only what leaves room for level objects is taken over.
static u8 g_push[0x1000];
static void MergePush(u8* real){ u32& n=*(u32*)(real+0xf10); u32 add=*(u32*)(g_push+0xf10); for(u32 i=0;i<add&&n<60;i++) memcpy(real+0x10+48*n++,g_push+0x10+48*i,48); }
static void AddShell(u8* barn,u32 kind,void* a,void* b,u64 s5,u64 s6,u64 s7,u64 s8,u64 s9,u64 s10,u64 s11){
    if(kind<10&&*(u32*)(Shells(barn,kind)+8)>=Caps()[kind]) return; Fn<void>(0x10f0a0,barn,kind,a,b,s5,s6,s7,s8,s9,s10,s11); }
// Two of the lists end up in a shader array of six elements: draw the first six only.
static void Glow(u8* glow,void* a,void* b,void* c){ for(int k=0;k<10;k++){ u32& n=*(u32*)(Shells(glow,k)+8); u32 top=k>=8?6:Caps()[k]; if(n>top) n=top; } Fn<void>(0x10e360,glow,a,b,c); }

// ---- life of the extra characters, right after the same step of the original one ----
static void Init(void* d,void* res){
    Fn<void>(0xa2ec0,d,res);
    for(auto& s:g_s){ s=Slot(); s.sh=(u8*)_aligned_malloc(BARN,64); memset(s.sh,0,BARN); s.d=s.sh+REMOTE; Fn<void>(0xa1e80,s.d); Fn<void>(0xa2ec0,(void*)s.d,res); *(u8**)(s.sh+0x68)=s.d; }
    Log("[multi] %d extra players created: %p %p %p",N,g_s[0].d,g_s[1].d,g_s[2].d); }
static void Load(void* d,void* a,void* b,void* c,void* e,void* f,const char* mesh,void* g,void* h,u8 remote){
    Fn<void>(0xa32c0,d,a,b,c,e,f,mesh,g,h,remote);
    for(auto& s:g_s) if(s.d){ Fn<void>(0xa32c0,(void*)s.d,a,b,c,e,f,mesh,g,h,remote); s.shown=s.have=false; }
    g_loaded=true; g_newLevel=GetTickCount64(); Log("[multi] extra players loaded"); }
static void ForgetGuards();
static void ForgetSeats(); static void ForgetExit();
static void DustEnd();
static void Unload(void* d,void* m){ DustEnd(); int old=g_game?*(int*)(P(g_game,0x1e0)+0x14):-1; g_stale=g_game&&*(int*)(P(g_game,0x1e0)+0x64)==old?*(u32*)(P(g_game,0x1e0)+0x28d98):0; for(auto& s:g_s) s.stale=s.sh&&*(int*)(s.sh+0x64)==old?*(u32*)(s.sh+0x28d98):0; Fn<void>(0xa3fe0,d,m); g_loaded=false; g_vars.clear(); ClothForget(); ForgetGuards(); ForgetSeats(); ForgetExit(); g_varLevel=-1; for(auto& s:g_s) if(s.d) Fn<void>(0xa3fe0,(void*)s.d,m); Log("[multi] extra players unloaded"); }
// What the level start-up object (0x173590) does for the built-in remote: outfit, skeleton, scale, "ready" flag.
static void Dress(u8* d,u8* like,u8* game){
    *(u32*)(d+0x1430)=*(u32*)(like+0x1430); u8* o=P(like,0x2238); if(!o||!like[0x1479]||(P(d,0x2238)==o&&d[0x1479])) return;
    u8* a=P(o,0xa0); u8* n=a?P(a,0x10):0; if(!n) return; n+=8; const char* name=*(u64*)(n+0x18)>=0x10?*(const char**)n:(const char*)n;
    *(u8**)(d+0x2238)=o; Fn<void>(0x263190,(void*)(d+0x160),*(void**)(game+0x28),name); d[0x1479]=1; Log("[multi] dressed as %s",name); }
static float Dist2(u8* a,u8* b){ float r=0; for(int k=0;k<3;k++){ float x=((float*)(a+0x10))[k]-((float*)(b+0x10))[k]; r+=x*x; } return r; }
static void UpdateLocal(u8* me,u8* game,void* dir,void* cam,u8* other,u8 f){ // "other" is who charges the scarf by touch: take the nearest
    for(auto& s:g_s) if(s.shown&&(!other||Dist2(me,s.d)<Dist2(me,other))) other=s.d; Fn<void>(0xa54a0,(void*)me,(void*)game,dir,cam,(void*)other,f); ForgetPose(me); }
// The visions after an altar and the white scene that opens the Summit are for one traveller: the game takes the partner's figure over and
// parks it far away, though the partner is in truth close by. Hide everybody else who is close for as long. The walk into the light
// at the very end is different: there the partner is only led behind the camera, and the others stay visible.
// Everybody is alone in a vision (the user's wish; the Canyon showed all four in one heap). From the moment all sit, as soon as the screen is covered,
// until the altar gives the controls back, the game's own partner is taken over as well (+0xa3, what HijackRemotePlayer sets) and put far below.
// The game puts everybody back to the altar long before that, behind a picture that covers the screen (g_back). From then on the others are
// shown again: they must be there when the altar comes into view, not appear one by one once the controls are given back.
static ULONGLONG g_visionAt, g_covered, g_back; static bool g_alone; static bool Bound(u8* game);
static void PutBack(){ if(!g_visionAt||g_back||!g_alone||GetTickCount64()-g_visionAt<15000) return; g_back=GetTickCount64(); Log("[multi] back at the altar, %llu ms after the vision began: the others are shown again",g_back-g_visionAt); }
static void Vision(u8* barn,u8* game){
    if(!g_visionAt) return; static bool held; ULONGLONG now=GetTickCount64(),t=now-g_visionAt; bool bound=Bound(game); if(t<100) held=false; held|=bound; if(!party::Active()||t>240000||(t>5000&&!bound&&(held||t>20000))){ g_visionDone=GetTickCount64(); Log("[multi] the vision is over after %llu ms",t); g_visionAt=g_back=0; g_alone=false; return; }
    if(g_back){ g_alone=now-g_back<500; if(!g_alone){ barn[0xa3]=0; return; } } // half a second: the others are put back at their own moment
    if(!g_alone&&((g_covered>=g_visionAt&&now>=g_covered)||t>30000)){ g_alone=true; Log("[multi] alone in the vision, %llu ms after it began",t); }
    if(!g_alone||!party::GameConnected()||!(barn[0xa2]||barn[0xa4])) return; barn[0xa3]=1; if(!barn[0xa4]) return; u8* d=barn+REMOTE; float to[4]; memcpy(to,barn+0xc0,16); to[1]-=300; for(int at:{0x10,0x90,0x1bf0}) memcpy(d+at,to,16); memset(d+0x20,0,16); memset(d+0x1c00,0,16); }
// The partner may not be linked yet when the Summit begins: nobody to park far away, and all three stood in one heap in the snow (the user, 2026-12-31: "often"). The level's own order to take the
// partner away (HijackRemotePlayer, 0x170cd0) runs every frame of the scene all the same: g_taken is when it ran last.
static ULONGLONG g_taken;
static bool Hidden(u8* barn,u8* game,Slot& s){
    if(g_alone) return true; if(g_taken&&GetTickCount64()-g_taken<300&&((float*)(barn+0xc0))[1]<400&&!strcmp((const char*)(game+0x1c02f0),"Level_Summit")) return true;
    float *me=(float*)(barn+0xc0),*mate=(float*)(barn+0x14700),*they=(float*)(s.sh+0x28d30); if(!barn[0xa4]||(me[1]>400&&!strcmp((const char*)(game+0x1c02f0),"Level_Summit"))) return false;
    auto away=[&](float* p){ float r=0; for(int i=0;i<3;i++) r+=(p[i]-me[i])*(p[i]-me[i]); return r>60.f*60.f; }; return away(mate)&&!away(they); }
// The game's own rare crash in fmod64 at level changes: the main thread deletes a level's sound bank (Sound::release, then the memory the
// sounds lie in) while the music thread is still reading its last piece from it (Sound::readData). Banks are now deleted ten seconds later.
struct OldBank { u8* bank; ULONGLONG when; }; static std::vector<OldBank> g_banks; static SRWLOCK g_bankLock=SRWLOCK_INIT;
static void DropBank(u8* bank){ if(!bank) return; AcquireSRWLockExclusive(&g_bankLock); g_banks.push_back({bank,GetTickCount64()}); ReleaseSRWLockExclusive(&g_bankLock); }
static void FreeBanks(){
    std::vector<u8*> old; ULONGLONG now=GetTickCount64(); AcquireSRWLockExclusive(&g_bankLock);
    for(size_t i=0;i<g_banks.size();) if(now-g_banks[i].when>10000){ old.push_back(g_banks[i].bank); g_banks.erase(g_banks.begin()+i); } else i++; ReleaseSRWLockExclusive(&g_bankLock);
    for(u8* b:old){ Fn<void>(0x2c8a90,(void*)b); Log("[multi] old sound bank deleted"); } }
static bool DelayBanks(){ // the only place that names the deleting function: lea rax,[2c8a90]
    if(getenv("JT_NOBANKWAIT")) return true; u8* s=B+0x2b7cf4; if(s[0]!=0x48||s[1]!=0x8d||s[2]!=0x05||s+7+*(int*)(s+3)!=B+0x2c8a90||!Near()){ Log("[multi] unexpected code at 2b7cf4"); return false; }
    u8* t=g_near+g_nearUsed; g_nearUsed+=16; Jump(t,(void*)DropBank); DWORD o; VirtualProtect(s,7,PAGE_EXECUTE_READWRITE,&o); *(int*)(s+3)=(int)(t-(s+7)); VirtualProtect(s,7,o,&o); FlushInstructionCache(GetCurrentProcess(),s,7); return true; }
// Falling sand breaks on a traveller and runs off the robe. The game tests every stream against me and its own partner only: the others are tested here, right after me.
static bool g_sand[N]; static void SandRuns(u8* d,bool hit,float dt,void* sound){ // what 0x129000 does with the two it knows, except the push: the others' places come over the network
    __declspec(align(16)) float v[4],n[4]; float k=*(float*)(B+0x3250868), l=0; const float* sp=(float*)(d+0x20); for(int i=0;i<4;i++) v[i]=sp[i]*k; for(int i=0;i<3;i++) l+=sp[i]*sp[i]; l=sqrtf(l); for(int i=0;i<4;i++) n[i]=l>1e-8f&&i<3?sp[i]/l:0;
    float& t=*(float*)(d+0x13d44); if(!(t>-1e6f&&t<1e6f)) t=0; float part=t/(*(float*)(B+0x2f90ad8)); part=part<0?0:part>1?1:part;
    for(int e=0;e<4;e++){ u8* o=d+0x9fa0+e*0x90; const u8* at=d+(e<2?0x2250:0x2260); memcpy(o+0x20,at,16); memcpy(o+0x50,at,16); memcpy(o+0x30,v,16); memcpy(o+0x40,e<2?(void*)(B+0x5c1e70):(void*)n,16); if(e>1) *(float*)(o+0x74)=part; o[0x84]=e<2?hit:t>0; }
    Fn<void>(hit?0x145f20:0x146220,sound,(void*)(d+0x1480)); if(hit&&!d[0x1478]&&*(float*)(d+0x3c)>3) t=*(float*)(B+0x2f90ad8); t-=dt; if(t<-1) t=-1; d[0x1478]=hit; }
static u8 SandHit(void* m,void* stream,u8* d,float* push){
    u8 r=Fn<u8>(0x12a2b0,m,stream,d,push); if(g_loaded&&g_game&&d==P(g_game,0x1e0)+LOCAL) for(auto& s:g_s) if(s.shown){ __declspec(align(16)) float p[4]={}; if(Fn<u8>(0x12a2b0,m,stream,s.d,p)) g_sand[&s-g_s]=true; } return r; }
static void Update(u8* barn,u8* game){
    FreeBanks(); if(g_loaded) SignOff();
    if(g_watch>0) g_watch--; POINT("before barn update"); MoveShells(P(game,0xf0)); static ULONGLONG recount; if(g_loaded&&(barn[0xa2]||barn[0xa4]||g_stale)) Recount(barn+REMOTE,*(u32*)(barn+0x28d98),recount,g_stale); Fn<void>(0x118030,barn,game); POINT("after barn update"); if(!g_loaded) return; u8* time=P(game,0x68); u8* q=P(game,0x178); u8* me=barn+LOCAL; Vision(barn,game);
    if(g_anew){ g_anew=false; for(auto& s:g_s) s.shown=false; }
    for(auto& s:g_s){ int i=(int)(&s-g_s); u8 *sh=s.sh,*d=s.d; Dress(d,barn+REMOTE,game);
        bool on=s.who&&s.have&&GetTickCount64()-s.last<5000&&*(int*)(sh+0x64)==*(int*)(barn+0x14)&&d[0x1479]&&!Hidden(barn,game,s);
        if(on&&!s.shown){ g_watch=45; POINT("before reset"); Fn<void>(0xa45d0,(void*)d); sh[0xa1]=1; sh[0xa2]=1; int own=*(int*)(me+0x74); *(int*)(d+0x74)=(own+1+i*6+(int)(s.who%6))%20; SendVars(game,s.who,true); Log("[multi] slot %d appears at %.1f %.1f %.1f",i,*(float*)(sh+0x28d30),*(float*)(sh+0x28d34),*(float*)(sh+0x28d38)); }
        if(!on){ if(s.shown) Log("[multi] slot %d disappears",i); s.shown=false; sh[0xa2]=0; Fn<void>(0xa40e0,(void*)d,(void*)P(game,0x150));
            Fn<void>(0x87880,(void*)(d+0x9b38)); continue; } // the robe and scarf are separate cloth: without this they stay hanging in the air
        s.shown=true; float& age=*(float*)(sh+0x28dc4); age+=*(float*)(time+0xc); Fn<void>(0x118730,sh,game);
        __declspec(align(16)) float dir[4]; float k=Fn<float>(0x117fd0,age); for(int j=0;j<4;j++) dir[j]=((float*)(sh+0x80))[j]*k;
        Recount(d,*(u32*)(sh+0x28d98),s.recount,s.stale); Fn<void>(0xa54a0,(void*)d,(void*)game,(void*)dir,(void*)(sh+0x90),(void*)me,(u8)(!q[0x4e]&&!q[0x4d])); SandRuns(d,g_sand[i],*(float*)(time+0xc),P(game,0x150)); g_sand[i]=false; POINT("after extra update"); } }
static void UpdateData(u8* barn,u8* game){ POINT("before data"); Fn<void>(0x118690,barn,game); POINT("after own data"); if(!g_loaded) return;
    for(auto& s:g_s) if(s.shown){ u8* real=P(game,0x1a8); memcpy(g_push,real,0x10); *(u32*)(g_push+0xf10)=0; *(u8**)(game+0x1a8)=g_push; Fn<void>(0xa6350,(void*)s.d,(void*)game,(void*)(s.sh+0x90),(u8)1); *(u8**)(game+0x1a8)=real; MergePush(real); POINT("after extra data"); } }
static void WearBody(u8* game,u8* d,int colour); static int ColourOf(u64 who); static bool g_colours;
// The symbol on the chest: its brightness is softFadeoutRate * (how far the scene lies behind it + depthExtra), cut to 0..1. The game has 1 and 1, which lifts
// the symbol out of the robe but also shows it through anybody up to a metre in front. Shorter and steeper: as bright on the robe, gone behind a neighbour.
static const float LIFT=.35f, FADE=1/.3f;
static void Emblem(u8* d){ for(int at:{0x860,0xf00}){ u8* m=P(d,at); m=m?P(m,0x10):0; if(!m) continue; void* v=(void*)P(m,0x18);
    if(float* z=Fn<float*>(0x273a00,v,(const char*)(B+0x5dfaf8))) *z=LIFT; if(float* z=Fn<float*>(0x273a00,v,(const char*)(B+0x5cf770))) *z=FADE; } }
static bool PatchLift(){ // the game writes 1 for me and its own partner just before drawing
    const u32 at[]={0x1177ca,0x1177fa,0x1178fc,0x11792c}; static const u8 was[6]={0xc7,0,0,0,0x80,0x3f}; for(u32 a:at) if(memcmp(B+a,was,6)){ Log("[multi] unexpected code at %x",a); return true; }
    for(u32 a:at){ DWORD o; VirtualProtect(B+a+2,4,PAGE_EXECUTE_READWRITE,&o); *(float*)(B+a+2)=LIFT; VirtualProtect(B+a+2,4,o,&o); FlushInstructionCache(GetCurrentProcess(),B+a,6); } return true; }
static void MoveRobe(u8* cloth,u8* d,int q); static bool g_robesMoved;
static void Render(u8* barn,u8* ctx){
    if(g_robesMoved&&g_loaded&&g_game){ u8* cloth=P(g_game,0x108); if((barn[0xa2]||barn[0xa4])&&barn[REMOTE+0x1479]) MoveRobe(cloth,barn+REMOTE,3); for(auto& s:g_s) if(s.shown) MoveRobe(cloth,s.d,(int)(&s-g_s)); } // cloth made anew since the update (after a jump to another place) would show everybody's colours in stripes
    POINT("before render"); if(g_loaded&&g_game&&(barn[0xa2]||barn[0xa4])&&barn[REMOTE+0x1479]) WearBody(g_game,barn+REMOTE,ColourOf(party::GamePartner())); if(g_colours&&g_loaded&&g_game) WearBody(g_game,barn+LOCAL,ColourOf(party::Self())); Emblem(barn+LOCAL); Emblem(barn+REMOTE); Fn<void>(0x117790,barn,ctx); POINT("after own render"); if(!g_loaded) return;
    for(auto& s:g_s) if(s.shown){ u8* d=s.d; // the remote half of 0x117790
        if(g_game) WearBody(g_game,d,ColourOf(s.who));
        Emblem(d);
        Fn<void>(0x274d70,(void*)(d+0x830)); Fn<void>(0x274d70,(void*)(d+0xed0));
        Fn<void>(0x274d70,(void*)(d+0x1e0)); Fn<void>(0x263aa0,(void*)(d+0x160),*(void**)(ctx+0x18));
        if(d[0xd40]) Fn<void>(0x263aa0,(void*)(d+0x7b0),*(void**)(ctx+0x60)); if(d[0x13e0]) Fn<void>(0x263aa0,(void*)(d+0xe50),*(void**)(ctx+0x60)); } }
static void Post(u8* barn){ POINT("after extra render"); Fn<void>(0x118df0,barn); POINT("after own post"); if(g_loaded) for(auto& s:g_s) if(s.shown) Fn<void>(0xa9d20,(void*)s.d); }

// Outfits. Robes of all other players are drawn in one go with one set of textures, so everybody would wear the same robe.
// The robe shader (Cloth_fs) reads the mask at 4u, and the colours at 2u plus 0 or 1/2: the two halves are the plain and the other
// version of the robe. Our own textures are four times as wide and have room for four players (0..2 extra players, 3 the game's own
// partner); u of a robe becomes u/4 + player/16. So the mask holds four whole masks side by side, a colour texture holds four left
// halves and then four right halves, and the fabric pattern, which uses the same coordinates, is simply repeated four times.
struct Sheet { ID3D11Texture2D* tex; ID3D11ShaderResourceView* view; u8 obj[0x120], in[0xC0]; }; static Sheet g_sheet[4], g_scarf[6]; static bool g_scarfOk; // colours, glow, mask, fabric; of robes and of scarves, which have two more: colours and glow of the charged part
struct Ref { void* vt; void *p,*a,*b; u64 f; }; static Ref g_body[4]; // Ninja, NinjaWhite and their glow
static int g_worn[4]={-1,-1,-1,-1}, g_again[4]; static bool g_sheetsOk;
static u32 Tier(u8* d){ u32 t=*(u32*)(d+0x70); return t>6?6:t; }
static u8* TexOf(void* handle){ u8* r=handle?P((u8*)handle,0x10):0; return r?P(r,0xc8):0; }
static ID3D11Texture2D* D3D(u8* obj){ u8* in=obj?P(obj,0x70):0; return in?*(ID3D11Texture2D**)(in+0x38):0; }
static u8* Tint(u8* obj,int colour,bool glow=false); static u8* TintOf(u8* o,int c,bool glow){ return Tint(o,c,glow); }
static bool CopyPart(int k,int q,u8* obj,int colour=0,bool scarf=false){ // put the textures of one player into our sheet; k==3: repeat the fabric
    bool dyed=k<2||k>3; if(dyed&&colour) obj=TintOf(obj,colour,k==1||k==5); ID3D11Texture2D* src=D3D(obj); if(!src) return false; D3D11_TEXTURE2D_DESC sd; src->GetDesc(&sd); Sheet& s=(scarf?g_scarf:g_sheet)[k]; if(k==3&&s.tex) return true;
    ID3D11Device* dev=0; src->GetDevice(&dev); ID3D11DeviceContext* c=0; dev->GetImmediateContext(&c); bool ok=true; u32 cw=sd.Width;
    if(!s.tex){ ID3D10Multithread* m=0; if(SUCCEEDED(c->QueryInterface(__uuidof(ID3D10Multithread),(void**)&m))){ m->SetMultithreadProtected(TRUE); m->Release(); }
        D3D11_TEXTURE2D_DESC d=sd; d.Width=sd.Width*4; d.Usage=D3D11_USAGE_DEFAULT; d.CPUAccessFlags=0; d.BindFlags=D3D11_BIND_SHADER_RESOURCE; d.MipLevels=1; while(d.MipLevels<sd.MipLevels&&(cw>>d.MipLevels)>1) d.MipLevels++;
        D3D11_SHADER_RESOURCE_VIEW_DESC v; (*(ID3D11ShaderResourceView**)(P(obj,0x70)+0x40))->GetDesc(&v); v.Texture2D.MostDetailedMip=0; v.Texture2D.MipLevels=d.MipLevels;
        ok=SUCCEEDED(dev->CreateTexture2D(&d,0,&s.tex))&&SUCCEEDED(dev->CreateShaderResourceView(s.tex,&v,&s.view));
        if(ok){ memcpy(s.obj,obj,sizeof s.obj); memcpy(s.in,P(obj,0x70),sizeof s.in); *(void**)(s.in+0x38)=s.tex; *(void**)(s.in+0x40)=s.view; *(void**)(s.obj+0x70)=s.in; }
        Log("[multi] outfit sheet %d: %ux%u, %u levels, format %u, %s",k,d.Width,d.Height,d.MipLevels,(u32)d.Format,ok?"made":"failed"); }
    D3D11_TEXTURE2D_DESC td; if(ok){ s.tex->GetDesc(&td); ok=td.Width==sd.Width*4&&td.Height==sd.Height&&td.Format==sd.Format; if(!ok) Log("[multi] outfit texture of another size: %ux%u",sd.Width,sd.Height); }
    if(ok) for(u32 m=0;m<td.MipLevels;m++){ u32 h=sd.Height>>m; if(!h) h=1; u32 parts=(dyed?2:1)*(scarf&&k!=3?2:1), w=(cw>>m)/parts; if(!w) break;
        for(u32 i=0;i<4;i++) if(k==3||i==(u32)q) for(u32 p=0;p<parts;p++){ D3D11_BOX b={p*w,0,0,p*w+w,h,1}; c->CopySubresourceRegion(s.tex,m,(p*4+i)*w,0,0,src,m,&b); } }
    c->Release(); dev->Release(); return ok; }
// Colours are chosen in the menu (party.cpp). The red of the cloth (hue 14) is turned to the new hue, saturation and brightness are multiplied; gold (28 and up), the
// frozen half (grey) and the dark face stay as they are. The white robe is hard to earn and stays white for everybody.
struct Colour { float hue,sat,val; }; static const Colour g_colour[party::COLOURS]={{14,1,1},{186,.75f,1},{152,.7f,.8f},{312,.6f,.9f}}; static int g_mine;
static int ColourOf(u64 who){ int c=party::Colour(who); if(c&&!g_colours){ g_colours=true; for(int& w:g_worn) w=-1; } return c; } // until somebody wears a colour, scarves are left to the game
static int Dye(u8* d,u64 who){ int c=ColourOf(who); return Tier(d)>3?0:c; }
static float Step(float a,float b,float x){ x=(x-a)/(b-a); x=x<0?0:x>1?1:x; return x*x*(3-2*x); }
// In the glowing pictures of robe and scarf the trim is white, and the red runs through orange into it: there is no gold to keep, so all of it is turned, and the
// way from red to orange is shortened, else an orange band stays on a turquoise robe.
static void Turn(float* c,const Colour& to,bool glow=false){ // r g b, 0..1
    float hi=(std::max)(c[0],(std::max)(c[1],c[2])), lo=(std::min)(c[0],(std::min)(c[1],c[2])), d=hi-lo; if(d<.02f||hi!=c[0]) return;
    float h=60*(c[1]-c[2])/d, sat=d/hi, w=(glow?Step(.04f,.2f,sat)*(1-Step(50,60,h)):Step(.35f,.55f,sat)*(1-Step(18,25,h)))*Step(.15f,.25f,hi); if(w<=0) return; if(glow) h=14+(h-14)*.4f;
    float H=fmodf(to.hue+h-14+720,360)/60, S=(std::min)(1.f,sat*to.sat), V=(std::min)(1.f,hi*to.val); for(int i=0;i<3;i++){ float k=fmodf((i==0?5.f:i==1?3.f:1.f)+H,6); float x=V-V*S*(std::max)(0.f,(std::min)(1.f,(std::min)(k,4-k))); c[i]+=(x-c[i])*w; } }
static u16 Turn565(u16 v,const Colour& to){ float c[3]={(v>>11)/31.f,(v>>5&63)/63.f,(v&31)/31.f}; Turn(c,to); return (u16)((int)(c[0]*31+.5f)<<11|(int)(c[1]*63+.5f)<<5|(int)(c[2]*31+.5f)); }
struct Tinted { ID3D11Texture2D* src; int colour, again; u32 when; u64 sum; Sheet s; }; static std::list<Tinted> g_tinted;
static u8* Tint(u8* obj,int colour,bool glow){ // the same texture in another colour, made once and refreshed twice (the first may still have been loading)
    static bool old; if(old!=g_oldGlow){ old=g_oldGlow; for(auto& t:g_tinted){ t.again=3; t.when=0; t.sum=0; } } glow=glow&&!g_oldGlow;
    ID3D11Texture2D* src=D3D(obj); if(!src||!g_colours||!colour) return obj; for(auto& t:g_tinted) if((u8*)t.s.obj==obj) return obj; Tinted* t=0; for(auto& x:g_tinted) if(x.src==src&&x.colour==colour) t=&x; u32 now=*(u32*)(B+0x3c94294);
    if(t&&(!t->again||now-t->when<60)) return t->s.obj; D3D11_TEXTURE2D_DESC d; src->GetDesc(&d); bool bc1=d.Format>=70&&d.Format<=72, plain=d.Format==87||d.Format==91; if(!bc1&&!plain){ static bool said; if(!said){ said=true; Log("[multi] cannot colour format %u",(u32)d.Format); } return obj; }
    ID3D11Device* dev=0; src->GetDevice(&dev); ID3D11DeviceContext* c=0; dev->GetImmediateContext(&c); ID3D10Multithread* m=0; if(SUCCEEDED(c->QueryInterface(__uuidof(ID3D10Multithread),(void**)&m))){ m->SetMultithreadProtected(TRUE); m->Release(); }
    if(!t){ g_tinted.emplace_back(); t=&g_tinted.back(); memset(t,0,sizeof *t); D3D11_TEXTURE2D_DESC n=d; n.Usage=D3D11_USAGE_DEFAULT; n.CPUAccessFlags=0; n.BindFlags=D3D11_BIND_SHADER_RESOURCE; D3D11_SHADER_RESOURCE_VIEW_DESC v; (*(ID3D11ShaderResourceView**)(P(obj,0x70)+0x40))->GetDesc(&v);
        if(FAILED(dev->CreateTexture2D(&n,0,&t->s.tex))||FAILED(dev->CreateShaderResourceView(t->s.tex,&v,&t->s.view))){ Log("[multi] coloured texture failed"); g_tinted.pop_back(); c->Release(); dev->Release(); return obj; }
        t->src=src; src->AddRef(); t->colour=colour; t->again=3; memcpy(t->s.obj,obj,sizeof t->s.obj); memcpy(t->s.in,P(obj,0x70),sizeof t->s.in); *(void**)(t->s.in+0x38)=t->s.tex; *(void**)(t->s.in+0x40)=t->s.view; *(void**)(t->s.obj+0x70)=t->s.in;
        Log("[multi] coloured texture %ux%u, format %u, colour %d",d.Width,d.Height,(u32)d.Format,colour); }
    t->again--; t->when=now; D3D11_TEXTURE2D_DESC r=d; r.Usage=D3D11_USAGE_STAGING; r.BindFlags=0; r.MiscFlags=0; r.CPUAccessFlags=D3D11_CPU_ACCESS_READ|D3D11_CPU_ACCESS_WRITE; ID3D11Texture2D* st=0;
    if(SUCCEEDED(dev->CreateTexture2D(&r,0,&st))){ c->CopyResource(st,src); const Colour& to=g_colour[colour]; bool same=false; D3D11_MAPPED_SUBRESOURCE z; // looked at again: is it still the picture coloured before?
        if(SUCCEEDED(c->Map(st,0,D3D11_MAP_READ,0,&z))){ u64 sum=1469598103934665603ull; u32 rows=bc1?(d.Height+3)/4:d.Height, n=(bc1?(d.Width+3)/4*8:d.Width*4)/8; for(u32 y=0;y<rows;y++){ const u64* p=(const u64*)((u8*)z.pData+y*z.RowPitch); for(u32 x=0;x<n;x++) sum=(sum^p[x])*1099511628211ull; } c->Unmap(st,0); same=sum==t->sum; t->sum=sum; }
        if(same){ st->Release(); c->Release(); dev->Release(); return t->s.obj; }
        for(u32 l=0;l<d.MipLevels;l++){ D3D11_MAPPED_SUBRESOURCE q; if(FAILED(c->Map(st,l,D3D11_MAP_READ_WRITE,0,&q))) continue; u32 w=(std::max)(1u,d.Width>>l),h=(std::max)(1u,d.Height>>l);
            if(plain) concurrency::parallel_for(0u,h,[&](u32 y){ for(u32 x=0;x<w;x++){ u8* p=(u8*)q.pData+y*q.RowPitch+x*4; float k[3]={p[2]/255.f,p[1]/255.f,p[0]/255.f}; Turn(k,to,glow); p[2]=(u8)(k[0]*255+.5f); p[1]=(u8)(k[1]*255+.5f); p[0]=(u8)(k[2]*255+.5f); } });
            else concurrency::parallel_for(0u,(h+3)/4,[&](u32 y){ for(u32 x=0;x<(w+3)/4;x++){ u16* p=(u16*)((u8*)q.pData+y*q.RowPitch+x*8); bool four=p[0]>p[1]; u16 a=Turn565(p[0],to),b=Turn565(p[1],to); u32& i=*(u32*)(p+2); // two end colours a block; their order tells how the others are mixed
                if(four&&a<b){ std::swap(a,b); i^=0x55555555; } else if(four&&a==b) i=0; else if(!four&&a>b){ std::swap(a,b); i^=~(i>>1)&0x55555555; } p[0]=a; p[1]=b; } });
            c->Unmap(st,l); }
        c->CopyResource(t->s.tex,st); st->Release(); }
    c->Release(); dev->Release(); return t->s.obj; }
static void MoveRobe(u8* cloth,u8* d,int q){ // texture coordinates of the robe: cloth barn +0x378080, one pair per point; u runs down the robe, 0..1/4
    u8* g=P(d,0x9b40); if(!g) return; int n=*(int*)(g+0x91b0); if(n>8) n=8;
    for(int j=0;j<n;j++){ u8* p=P(g,j*32); p=p?P(p,0x10):0; p=p?P(p,0x18):0; if(!p||(*(int*)(p+0xc94)!=4&&!(g_scarfOk&&*(int*)(p+0xc94)==5))) continue; u64 i=(p-cloth-0x80)/0xd00; if(i>=0x300) continue;
        u8* r=cloth+0x270080+i*0xe0; u32 at=*(u32*)(r+0x44),num=*(u32*)(r+0x54); if(!num||at+num>24576) continue; float* uv=(float*)(cloth+0x378080)+at*2; float a=9,b=-9; for(u32 k=0;k<num;k++){ float u=uv[k*2]; if(u<a) a=u; if(u>b) b=u; }
        if(b-a>0.1f){ // as the game made it
            // The root of a scarf (v below 1/32) is painted by the shader with one fixed point of the picture, u 0.15625, which in our wide sheet is always player 2's. So the
            // root is kept out of that range: its points get a place that is plain cloth in both pictures, the empty and the charged one (the thin line at 51 of 512).
            if(*(int*)(p+0xc94)==5) for(u32 k=0;k<num;k++) if(uv[k*2+1]<.0316f){ if(uv[k*2+1]<.0285f) uv[k*2]=51.5f/512; uv[k*2+1]=.0316f; }
            for(u32 k=0;k<num;k++) uv[k*2]=uv[k*2]*0.25f+q/16.f; }
        else { int now=(int)((a+b)*8); if(now!=q) for(u32 k=0;k<num;k++) uv[k*2]+=(q-now)/16.f; } } }
static void Wear(u8* game,u8* d,int q){ // every frame for every other player in sight
    u8* cloth=P(game,0x108); void* res=P(game,0x28); u32 t=Tier(d); int tint=Dye(d,q==3?party::GamePartner():g_s[q].who), key=(int)t+8*tint+64*g_oldGlow; if(g_worn[q]!=key){ g_again[q]=3; }
    if(g_again[q]>0&&(g_worn[q]!=key||*(u32*)(B+0x3c94294)%60==(u32)q)){ // copied a few times over: the texture may still be loading
        Fn<void>(0x8ab10,(void*)cloth,4,res,((char**)(B+0x5c41f0))[t],((char**)(B+0x5c4230))[t],((char**)(B+0x5c4268))[t]); bool ok=true;
        for(int k=0;k<3;k++) ok=CopyPart(k,q,TexOf(P(cloth,0x666d70+4*0x630+k*0x28)),tint)&&ok; ok=CopyPart(3,0,TexOf(P(cloth,0x6698c0)))&&ok;
        if(g_worn[q]!=key) Log("[multi] player %d wears outfit %u, colour %d",q,t,tint); g_worn[q]=key; g_again[q]--; g_sheetsOk=ok;
        if(g_colours){ // scarves: colours at u plus 0..3 quarters (red, red, frozen, white), mask at 2u plus 0 or 1/2 (signs or none)
            auto put=[&]{ Fn<void>(0x8ab10,(void*)cloth,5,res,(char*)(B+0x6787c8),(char*)(B+0x6787b0),(char*)(B+0x6787e0)); }; put(); bool fine=true;
            for(int k=0;k<3;k++) fine=CopyPart(k,q,TexOf(P(cloth,0x666d70+5*0x630+k*0x28)),tint,true)&&fine; fine=CopyPart(3,0,TexOf(P(cloth,0x6698c0)),0,true)&&fine; fine=CopyPart(4,q,TexOf(P(cloth,0x6698e8)),tint,true)&&CopyPart(5,q,TexOf(P(cloth,0x669910)),tint,true)&&fine; g_scarfOk=fine; put(); } }
    g_robesMoved=g_sheetsOk; if(g_sheetsOk) MoveRobe(cloth,d,q); }
static void SetRobe(u8* inst,const char* name,void* tex){ // the game gives the drawing element its textures
    u8* k=g_game?P(g_game,0x108):0; u8* robe=k?k+0x666ee8+4*0x630:0;
    if(inst==robe&&g_sheetsOk) { static const char* names[4]={"textureAtlasA","textureAtlasB","textureMask","textureDetail"}; for(int i=0;i<4;i++) if(!strcmp(name,names[i])) tex=g_sheet[i].obj; }
    if(k&&inst==k+0x666ee8+5*0x630&&g_scarfOk){ static const char* names[6]={"textureAtlasA","textureAtlasB","textureMask","textureDetail","textureFilledA","textureFilledB"}; for(int i=0;i<6;i++) if(!strcmp(name,names[i])) tex=g_scarf[i].obj; }
    if(k&&(inst==k+0x666ee8+2*0x630||inst==k+0x666ee8+3*0x630)&&g_mine&&tex&&(!strncmp(name,"textureAtlas",12)||!strncmp(name,"textureFilled",13))) tex=Tint((u8*)tex,g_mine,name[strlen(name)-1]=='B'); Fn<void>(0x273640,inst,name,tex); }
// The robe shader paints everything more than a metre above the owner's feet with sand (dudeCenter.y). Robes of all others share one
// value, so somebody down in a valley covered the others with sand: keep the highest of this frame. Same for scarves.
static void SetCenter(u8* inst,const char* name,const float* v){
    u8* k=g_game?P(g_game,0x108):0; float c[4]={v[0],v[1],v[2],v[3]};
    for(int e=0;e<2;e++) if(k&&inst==k+0x666ee8+(4+e)*0x630){ static u32 frame[2]; static float top[2]; u32 now=*(u32*)(B+0x3c94294); if(frame[e]!=now||c[1]>top[e]){ frame[e]=now; top[e]=c[1]; } c[1]=top[e]; }
    Fn<void>(0x273200,inst,name,(const float*)c); }
static void WearBody(u8* game,u8* d,int colour){ // body and hood: red or white
    static const char* names[4]={"Ninja","NinjaWhite","NinjaGlow","NinjaWhiteGlow"}; void* res=P(game,0x28);
    for(int i=0;i<4;i++) if(!g_body[i].vt){ g_body[i].vt=B+0x5cd680; Fn<void>(0x8ee60,res,names[i],(void*)&g_body[i]); }
    int w=Tier(d)>3; u8 *a=TexOf(g_body[w].p),*b=TexOf(g_body[2+w].p); if(!w&&colour){ if(a) a=Tint(a,colour); if(b) b=Tint(b,colour); } if(a) Fn<void>(0x273640,(void*)(d+0x1e0),"textureAtlasA",(void*)a); if(b) Fn<void>(0x273640,(void*)(d+0x1e0),"textureAtlasB",(void*)b); }
static void WearOwn(u8* game){ // my own robe and body, and the body of the game's partner
    u8 *barn=P(game,0x1e0),*me=barn+LOCAL,*cloth=P(game,0x108); static int was=-1, again; static u8* seen; int c=Dye(me,party::Self()); if(!g_colours) return; u32 t=Tier(me); bool now=false; int key=(int)t+8*c+64*g_oldGlow; if(key!=was||seen!=cloth){ was=key; seen=cloth; again=3; now=true; Log("[multi] my colour %d",c); }
    g_mine=c; if(again>0&&(now||*(u32*)(B+0x3c94294)%60==0)){ again--; Fn<void>(0x8ab10,(void*)cloth,2,(void*)P(game,0x28),((char**)(B+0x5c41f0))[t],((char**)(B+0x5c4230))[t],((char**)(B+0x5c4268))[t]);
        Fn<void>(0x8ab10,(void*)cloth,3,(void*)P(game,0x28),(char*)(B+0x6787c8),(char*)(B+0x6787b0),(char*)(B+0x6787e0)); } }
// The object that dresses robes and scarves every frame (material, tint, scarf length and glow) knows two characters only.
// Without it cloth keeps the values it was created with and looks blank. Every extra player gets a state of its own.
struct Cape { float len, max; u32 last, mode; u8* fx; u64 handle; }; static Cape g_cape[N];
static float Ratio(float a,float b){ float r=a/(b<1?1:b); return r<0?0:r>1?1:r; }
static void CapeInit(u8* r,u8* game){
    Fn<void>(0x217630,r,game); u32 full=*(u32*)(B+0x731fb0);
    for(auto& s:g_s) if(s.d){ Cape& c=g_cape[&s-g_s]; memset(&c,0,sizeof c); u32 n=*(u32*)(s.d+0x68),m=*(u32*)(s.d+0x6c); c.len=Ratio((float)n,(float)m); c.max=Ratio((float)m,(float)full); c.handle=0xffffffff;
        c.fx=Fn<u8*>(0xc4d10,(void*)P(game,0x140),(void*)P(game,0xb0),"CapeGrow"); if(!c.fx){ c.fx=P(r,0x48); Log("[multi] no own scarf effect for slot %d",(int)(&s-g_s)); }
        c.fx[0x94]=0; u8* o=P(c.fx,0x10); if(o) o=P(o,0x10); if(o) o[0x1b7]=c.fx[0xc6]!=0; } }
static bool Snow(u8* game){ const char* l=(const char*)(game+0x1c02f0); return !strcmp(l,"Level_Mountain")||!strcmp(l,"Level_Summit")||!strcmp(l,"Level_Credits"); }
// Where the cloth is caught between two balls of the body (sitting on the ground: legs), a few of its points jump 2 to 10 cm to and fro every frame, for as long as the pose lasts: each ball pushes them
// to the other one. Such a point (the same way back 6 frames running) is held for a second and a half at the mean of its two places. tests/jitter.py, tests/robemenu.sh.
struct Tangle { void* piece; std::vector<float> was[2]; std::vector<u8> run,hold; bool told; }; static Tangle g_tangle[N+2];
static void Untangle(u8* game,u8* d,Tangle& t,const char* who){
    u8 *cloth=P(game,0x108),*g=P(d,0x9b40),*piece=0; if(!cloth||!g){ t.piece=0; return; } int n=*(int*)(g+0x91b0); u32 at=0,num=0;
    for(int j=0;j<n&&j<8;j++){ u8* p=P(g,j*32); p=p?P(p,0x10):0; p=p?P(p,0x18):0; if(!p||(*(int*)(p+0xc94)!=4&&*(int*)(p+0xc94)!=2)) continue; u64 i=(p-cloth-0x80)/0xd00; if(i>=0x300) continue;
        u8* r=cloth+0x270080+i*0xe0; if(*(u32*)(r+0x54)>num){ piece=p; at=*(u32*)(r+0x44); num=*(u32*)(r+0x54); } }
    if(!piece||at+num>24576){ t.piece=0; return; } float *q=(float*)(cloth+0x2a0080)+at*4,*prev=(float*)(cloth+0x300080)+at*4,*o=(float*)(d+0x10); std::vector<float> now(num*3); for(u32 i=0;i<num;i++) for(int k=0;k<3;k++) now[i*3+k]=q[i*4+k]-o[k];
    if(t.piece!=piece||t.run.size()!=num){ t.piece=piece; t.told=false; t.run.assign(num,0); t.hold.assign(num,0); t.was[0]=t.was[1]=now; return; }
    static float from[N+2][3]; float* f=from[&t-g_tangle],go=0; for(int k=0;k<3;k++){ go+=(o[k]-f[k])*(o[k]-f[k]); f[k]=o[k]; } if(go>.004f*.004f) std::fill(t.hold.begin(),t.hold.end(),(u8)0); // walking shakes it loose
    int bad=0; for(u32 i=0;i<num;i++){ float *x=&now[i*3],*a=&t.was[0][i*3],*b=&t.was[1][i*3],s=0,r=0; for(int k=0;k<3;k++){ s+=(x[k]-a[k])*(x[k]-a[k]); r+=(x[k]-b[k])*(x[k]-b[k]); }
        if(t.hold[i]){ t.hold[i]--; bad++; for(int k=0;k<3;k++){ x[k]=(x[k]+a[k])/2; q[i*4+k]=prev[i*4+k]=x[k]+o[k]; } continue; }
        if(s>.006f*.006f&&r<s*.16f){ if(++t.run[i]>=6){ t.run[i]=5; t.hold[i]=90; } } else t.run[i]=0; }
    t.was[1].swap(t.was[0]); t.was[0].swap(now); if(bad&&!t.told){ t.told=true; Log("[multi] robe of %s calmed, %d points",who,bad); } }
static void UntangleAll(u8* game,bool theirs){
    static const char* who[N]={"slot 0","slot 1","slot 2"}; u8* barn=P(game,0x1e0); Untangle(game,barn+LOCAL,g_tangle[N],"mine"); if(theirs) Untangle(game,barn+REMOTE,g_tangle[N+1],"the partner"); else g_tangle[N+1].piece=0;
    for(auto& s:g_s) if(s.shown) Untangle(game,s.d,g_tangle[&s-g_s],who[&s-g_s]); else g_tangle[&s-g_s].piece=0; }
static void CapeUpdate(u8* r,u8* game){
    POINT("before cape"); Fn<void>(0x2177c0,r,game); POINT("after own cape"); if(!g_loaded) return; WearOwn(game); u8* barn=P(game,0x1e0); u8* own=barn+REMOTE; float dt=*(float*)(P(game,0x68)+0x10);
    bool theirs=(barn[0xa2]||barn[0xa4])&&!own[0x201c]&&*(int*)(barn+0x64)==*(int*)(barn+0x14); bool first=!theirs;
    if(theirs) Wear(game,own,3);
    for(auto& s:g_s){ Cape& c=g_cape[&s-g_s]; if(!c.fx) continue; u8* d=s.d;
        if(!s.shown){ if(c.fx!=P(r,0x48)) c.fx[0x94]=0; continue; }
        if(first){ first=false; u32 t=*(u32*)(d+0x70); if(t>6) t=6; void* a=P(game,0x108); void* res=P(game,0x28); // textures of the others are shared: take the first one's outfit
            Fn<void>(0x8ab10,a,4,res,((char**)(B+0x5c41f0))[t],((char**)(B+0x5c4230))[t],((char**)(B+0x5c4268))[t]);
            Fn<void>(0x8ab10,a,5,res,(char*)(B+0x6787c8),(char*)(B+0x6787b0),(char*)(B+0x6787e0));
            if(P(own,0x2238)&&*(u32*)(r+0x14)!=*(u32*)(d+0x70)){ *(u32*)(own+0x70)=*(u32*)(r+0x14)=*(u32*)(d+0x70); Fn<void>(0x217c30,r,(u8)0,game); } }
        Wear(game,d,(int)(&s-g_s));
        c.mode=(Tier(d)>3?2:0)+(Snow(game)?1:0); // scarf look, as 0x217c30 sets it for the partner
        Fn<void>(0x217a70,r,d,*(float*)(B+0x3c943dc),*(float*)(B+0x3763b38),*(float*)(B+0x3763b3c));
        Fn<void>(0x24c010,(void*)d,dt,(void*)&c,(void*)0,(void*)0,(void*)P(game,0x150)); POINT("after extra cape"); } UntangleAll(game,theirs); }
// Touching travellers glow, sparkle and fill each other's scarf. The game (LinkModule) works that out for its own pair only, so
// the same function is run for me and every extra player, each with a state of its own, and the results are added up.
// Whether two others touch each other needs no work here: everybody sends "I am touching somebody" (+0x50) with their state.
struct LinkSide { float flash; u32 pad; u8* fx[3]; u64 hum, tone; }; // as the game lays it out: LinkEnable, Link, LinkGlitter, two sounds
struct Touch { LinkSide me, them; float t[4]; u8 was[2]; }; static Touch g_touch[N]; static u8 g_noFx[0x100];
static void LinkReset(Touch& t){ memset(t.t,0,sizeof t.t); t.was[0]=t.was[1]=0; t.me.flash=t.them.flash=0; for(auto f:t.them.fx) if(f) f[0x94]=0; }
static void LinkInit(u8* m,u8* game){
    Fn<void>(0x2152a0,m,game); static const char* names[3]={"LinkEnable","Link","LinkGlitter"};
    for(auto& t:g_touch){ memset(&t,0,sizeof t); t.me.hum=t.me.tone=t.them.hum=t.them.tone=~0ull; for(int k=0;k<3;k++){ t.me.fx[k]=g_noFx;
        u8* f=Fn<u8*>(0xc4d10,(void*)P(game,0x140),(void*)P(game,0xb0),names[k]); if(!f){ t.them.fx[k]=g_noFx; Log("[multi] no own effect %s for slot %d",names[k],(int)(&t-g_touch)); continue; }
        t.them.fx[k]=f; f[0x94]=0; u8* o=P(f,0x10); if(o) o=P(o,0x10); if(o) o[0x1b7]=f[0xc6]!=0; } } }
// The cloth simulation has room for 128 balls: 33 per body and 2 that notice touched cloth. Four travellers need 140, and the last one got no touch at all. So with
// two or more extra players each of them gets 23 body balls; that also leaves a few for the level. A ball without a place has the number 0xffff, as in the game.
// The balls are of three kinds (+0x180): 24 keep the robe out of the body (one of them kind 3), the last 9 (kind 1) keep the scarf on top of the robe. All 9 stay, or
// the scarf hangs through its owner; of the robe's balls those go that lie almost inside their neighbours (chosen by measuring a walking traveller, about 1 cm off).
static void BodyBalls(u8* body,void* cloth,void* bones){
    enum { All=33, Few=23 }; static const u8 keep[Few]={0,1,2,5,7,8,9,11,12,16,19,20,21,23,24,25,26,27,28,29,30,31,32}; int shown=0; bool extra=false; if(g_loaded) for(auto& s:g_s) if(s.shown){ shown++; extra|=body==s.d+0x9b38; }
    u8* g=P(body,0x10); if(!extra||shown<2||!g||*(u32*)(g+0x210)!=All){ Fn<void>(0x87ad0,body,cloth,bones); return; }
    void* node[All]; u8 kind[All]; u16 no[Few]; memcpy(node,g,sizeof node); memcpy(kind,g+0x180,sizeof kind);
    for(int i=0;i<Few;i++){ ((void**)g)[i]=node[keep[i]]; g[0x180+i]=kind[keep[i]]; } *(u32*)(g+0x210)=Few; Fn<void>(0x87ad0,body,cloth,bones); memcpy(no,g+0x1b0,sizeof no);
    memcpy(g,node,sizeof node); memcpy(g+0x180,kind,sizeof kind); *(u32*)(g+0x210)=All; memset(g+0x1b0,0xff,All*2); for(int i=0;i<Few;i++) *(u16*)(g+0x1b0+keep[i]*2)=no[i]; }
// Level elements that look at each traveller in turn: me, then the game's partner. The extra players are added where they look at me,
// because that call always happens. Their own answer is not needed: these functions leave their marks in the element itself.
static bool ClothSing(void* m,float dt,u8* me,void* sound,u64 a,u64 b,void* cloth){ // GlowIndividualCloth: cloth lights up near a traveller
    static void* seen[16]; static int at; bool known=false; for(void* x:seen) known|=x==m; if(!known){ seen[at++&15]=m; Log("[multi] glowing cloth element %p",m); } // cloths.py reads it
    if(g_loaded) for(auto& s:g_s) if(s.shown) Fn<bool>(0x179630,m,dt,s.d,sound,a,b,cloth); return Fn<bool>(0x179630,m,dt,me,sound,a,b,cloth); }
// EventOnClothColor (0x167d30) sets the small scarves free once they are coloured by a song. Cloth far from the camera is not simulated and never takes
// colour, so whoever stood far away kept the scarves hanging. Who saw it tells the others, and there the same effects start.
// +0x9 waiting, +0x50 effects, +0x5c only once.
static std::map<u8*,char> g_freed; enum { Told=1, Done=2 };
static void ClothColour(u8* t,u8* game){
    if(!g_loaded||!party::Active()||!t[9]){ Fn<void>(0x167d30,t,game); return; }
    if(g_freed[t]&Told){ g_freed[t]=Done; u8* list=P(t,0x50); u8** e=(u8**)P(list,8); for(u64 i=0,n=*(u64*)(list+0x10);i<n&&i<256;i++){ u8* x=e[i]?Fn<u8*>(0xc2bd0,(void*)e[i]):0; if(x) ((void(*)(void*))(*(void***)x)[5])(x); } t[9]=!t[0x5c]; return; }
    Fn<void>(0x167d30,t,game); if(t[9]) return; g_freed[t]=Done;
    struct { Head h; u16 i; } m; m.h=MakeHead(mCloth,game); m.i=*(u16*)(t+0x10); u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) party::Send(f[i],&m,sizeof(Head)+2,true); Log("[multi] scarves %d set free",m.i); }
static void ClothIn(u8* game,u32 i,u64 from){
    u8* tb=P(game,0x258); u8* t=i<*(u32*)(tb+0x4008)?*(u8**)(tb+8+i*8):0; if(!t||*(u8**)t!=B+0x65f268||!t[0x5c]||(g_freed[t]&Done)) return;
    Log("[multi] scarves %u set free by %llu%s",i,from,t[9]?"":", not waiting here yet"); g_freed[t]|=Told; }
// Frozen cloth on the mountain (FrozenCloth, class 0x66bae8) thaws strip by strip near a song or a traveller and stays thawed, but again only where it is
// simulated: who came later found it frozen. The warmth of every strip is read where the game's own NetworkCloth (0x176eb0) reads it, and a strip that
// thawed by a quarter is warmed whole for everybody the way that element does it: +0xcc8 at least so warm, +0xccc obey.
struct Strip { u8* at; u16 el; u8 cloth, no; }; static std::map<u32,bool> g_warm; // strips that thawed here
template<class T> static void EachStrip(u8* game,T f){
    u8* tb=P(game,0x258); for(u32 i=0,n=*(u32*)(tb+0x4008);i<n&&i<2048;i++){ u8* t=*(u8**)(tb+8+i*8); if(!t||*(u8**)t!=B+0x66bae8) continue; u8* l=P(t,0x48); if(!l) continue; u8** o=(u8**)P(l,8);
        for(u64 j=0,m=*(u64*)(l+0x10);j<m&&j<64;j++){ u8* g=o[j]?P(o[j],0xf40):0; if(!g) continue; for(u32 q=0,k=*(u32*)(g+0x91b0);q<k&&q<6;q++){ u8* x=P(g,q*0x20); if(x) x=P(x,0x10); if(x) x=P(x,0x18); if(x) f(Strip{x,(u16)i,(u8)j,(u8)q}); } } } }
static void ShareThaw(u8* game){
    static ULONGLONG last,full; ULONGLONG now=GetTickCount64(); u64 f[3]; int c; if(now-last<300||!g_loaded||!party::Active()||!(c=party::Friends(f))||strcmp((const char*)(game+0x1c02f0),"Level_Mountain")) return; last=now;
    u8* w=P(game,0x108); bool all=now-full>5000; if(all) full=now; std::vector<u8> m(sizeof(Head)); Head h=MakeHead(mCloth,game); memcpy(&m[0],&h,sizeof h); int fresh=0;
    EachStrip(game,[&](Strip s){ long long i=(s.at-w-0x80)/0xd00+(long long)*(u32*)(w+0x666d60)*0x300; if(i<0||i>=0x900) return; u8* e=w+0x5e80a0+i*0xb0; u32 id=s.el|s.cloth<<16|s.no<<24;
        bool had=g_warm.count(id)!=0; if(!had&&s.at[0xccc]) return; if(!had&&(!e[0xa1]||!s.at[0xc68]||!(*(float*)(e+0x78)>.25f))) return; if(!had){ g_warm[id]=true; fresh++; } *(float*)(s.at+0xcc8)=1; s.at[0xccc]=1; /* the whole strip, here too, so that all see the same */ if((!had||all)&&m.size()<1000) m.insert(m.end(),(u8*)&id,(u8*)&id+4); });
    if(fresh) Log("[multi] %d frozen strips thawed here",fresh); if(m.size()>sizeof h) for(int i=0;i<c;i++) party::Send(f[i],&m[0],(u32)m.size(),true); }
static void ThawIn(u8* game,const u8* p,const u8* e){
    std::map<u32,bool> ids; for(;p+4<=e;p+=4){ u32 id; memcpy(&id,p,4); ids[id]=true; } int n=0;
    EachStrip(game,[&](Strip s){ if(!s.at[0xc68]||s.at[0xccc]||!ids.count(s.el|s.cloth<<16|s.no<<24)) return; *(float*)(s.at+0xcc8)=1; s.at[0xccc]=1; n++; }); if(n) Log("[multi] %d frozen strips thawed by another traveller",n); }
static void ClothForget(){ g_freed.clear(); g_warm.clear(); }
static void ClothTouch(u8* m,void* cloth,u8* me){ // EventFromCloth: the others count only where the level says so
    Fn<void>(0x165650,m,cloth,me); if(g_loaded&&(m[0x64]||m[0x65])) for(auto& s:g_s) if(s.shown) Fn<void>(0x165650,m,cloth,s.d); }
static bool AnyInside(u8* me,void* region){ // is any traveller in the region
    if(Fn<bool>(0x150880,me,region)) return true; if(g_loaded) for(auto& s:g_s) if(s.shown&&Fn<bool>(0x150880,s.d,region)) return true; return false; }
// In a pair one side is the host (barn+8). The game also uses that to share out the creatures: each is moved by the host or by the
// partner, so every pair must keep its own host. Only elements with one answer for the whole party (cloth events, synchronised
// triggers, the wind on the mountain) must not be decided by two hosts: for them the traveller with the lowest id is the host.
static u64 g_leader; // who that is
static bool PartyHost(u8* barn){
    bool extra=false; u64 low=party::Self(); if(g_loaded) for(auto& s:g_s) if(s.shown){ extra=true; if(s.who<low) low=s.who; } if(!extra){ g_leader=0; return barn[8]!=0; }
    if(Linked(barn,party::GamePartner())&&party::GamePartner()<low) low=party::GamePartner(); g_leader=low; return low==party::Self(); }
static bool LedByMate(){ u8* barn=P(g_game,0x1e0); PartyHost(barn); return g_leader&&g_leader==party::GamePartner()&&Linked(barn,g_leader); }
template<u32 F> static void AsParty(void* m,u8* game){ u8* barn=P(game,0x1e0); u8 own=barn[8]; barn[8]=PartyHost(barn); Fn<void>(F,m,game); barn[8]=own; }
// At altars, level starts and cutscenes the game leads each traveller to a marked place (GrindToPos), and there are only two: one for the
// host and one for the partner. With more travellers every pair would sit down inside the other one, so places are given out by id over
// the whole party: the first two get the game's own, the next two the ends of the same row, or the middle where the two are far apart.
static bool AtAltar(u8* t){ return t[0xc1]&&P(t,0xd8)&&*(u64*)(P(t,0xd8)+0x10); } // of all marked places only the altar's starts something once I am there
static const float ROOM=.95f; // between neighbours when there are three or more: the game's 0.6..0.7 m makes them push one another
static float g_spawn[3]; // where the level begins
static const float BEHIND=1.6f; // the mountain begins in a gorge only two can walk abreast in: the third and fourth go behind the first two
static bool Mountain(u8* game){ return !strcmp((const char*)(game+0x1c02f0),"Level_Mountain"); }
static float* Where(u64 who); static float Flat(const float* a,const float* b);
static u8* Seat(u8* t,float* pos,bool pair,bool host){
    if(g_loaded&&t[0xc1]&&P(t,0x98)&&!P(t,0xa0)){ // the first level is meant for one: one place for everybody at its altar and in its scenes (the title at the first symbol). A row beside it, ordered by id
        bool altar=AtAltar(t),end=*(int*)(P(g_game,0x1e0)+0x14)>=8; /* the three scenes of the credits have one place each: all stood in one point there and warmed each other (the user, 2026-12-31) */ u64 f[3]; int c=party::Friends(f),rank=0,here=0; u8* own=Fn<u8*>(0x16ff10,t,pos,pair,host); for(int i=0;i<c;i++){ rank+=f[i]<party::Self(); float* he=Where(f[i]); here+=he&&Flat(he,(float*)(own+0x10))<60; } if(!c||(!altar&&!end&&(strcmp((const char*)(g_game+0x1c02f0),"Level_Graveyard")||(g_visionAt?GetTickCount64()-g_visionAt<15000:!here)))) return own; /* the vision begins with everybody alone, in the middle of the picture; 24 s later, behind the picture of the mountain, all are put back to the altar: there each needs a place again. The other levels have two places for that, and single ones only for the pictures inside a vision */
        __declspec(align(16)) static u8 row[0x80]; memcpy(row,own,0x80); float* p=(float*)(row+0x10),*q=(float*)(row+0x20),side=end?0:(rank-c*.5f)*(c>1||!altar?ROOM:.68f);
        if(end){ float on=(rank-c*.5f)*(c>2?1.f:1.2f); if(fabsf(p[0]-369.06f)<1&&fabsf(p[2]-776.81f)<1){ p[0]+=1; p[2]+=.3f; static const float three[3]={-1.5f,-.5f,.7f}; if(c==2) on=three[rank]; /* a post in the middle hides whoever stands behind it */ } p[0]+=on; } /* a row along the bridge (the user). Its piece there is 3.4 by 1.9 m, from x 368.4 to 371.7, and the mark is near its end */
        p[0]+=side*(1-2*(q[1]*q[1]+q[2]*q[2])); p[2]+=side*2*(q[0]*q[2]-q[3]*q[1]); if(altar) g_seated=GetTickCount64(); else PutBack(); Log("[multi] %s place %d of %d: %.1f %.1f %.1f",altar?"altar":"scene",rank+1,c+1,p[0],p[1],p[2]); return row; }
    u8* own=Fn<u8*>(0x16ff10,t,pos,pair,host); if(!g_loaded||!P(t,0xa0)||!P(t,0x98)) return own;
    if(t[0xc1]) g_seated=GetTickCount64(); bool local=t[0xc1]!=0; if(local) PutBack(); u8* barn=P(g_game,0x1e0); u64 mate=party::GamePartner(),who=local?party::Self():mate,f[3]; int c=party::Friends(f),rank=party::Self()<who; bool known=local&&!Linked(barn,mate);
    for(int i=0;i<c;i++){ rank+=f[i]<who; known|=f[i]==mate; } if(!c||!known) return own; // numbered over the whole party, not only those already here: people enter a level one after another, and each must still get a place of their own
    u8* a=Fn<u8*>(0x16ff10,t,pos,true,local),*b=Fn<u8*>(0x16ff10,t,pos,true,!local); float* pa=(float*)(a+0x10),*pb=(float*)(b+0x10),d[3],len=0;
    for(int i=0;i<3;i++){ d[i]=pb[i]-pa[i]; len+=d[i]*d[i]; } if(len<0.01f) return own; float k=len<2.6f||!strcmp((const char*)(g_game+0x1c02f0),"Level_Summit")?-1.f:1.f/3; // the lift-off: 2 m apart, no room in between
    __declspec(align(16)) static u8 copy[2][0x80]; u8* m=copy[local]; memcpy(m,rank&1?b:a,0x80); float* p=(float*)(m+0x10);
    float wx=p[0]-g_spawn[0],wz=p[2]-g_spawn[2],way=sqrtf(wx*wx+wz*wz); bool gorge=Mountain(g_game)&&c>1&&way>3&&way<30; if(gorge&&rank>1){ p[0]-=wx/way*BEHIND; p[2]-=wz/way*BEHIND; }
    if(rank>1&&!gorge) for(int i=0;i<3;i++) p[i]+=rank&1?-d[i]*k:d[i]*k;
    float want=k<0?ROOM:ROOM*c; if(c>1&&!gorge&&len<want*want){ float w=want/sqrtf(len); 
        for(int i=0;i<3;i+=2){ float mid=(pa[i]+pb[i])/2; p[i]=mid+(p[i]-mid)*w; } }
    Log("[multi] place %d for %s: %.1f %.1f %.1f",rank+1,local?"me":"the partner",p[0],p[1],p[2]); return m; }
// The altar waits for everybody. Being seated starts a list: sit down, and (some seconds later) the vision, after which the gate opens; from the
// second level on the list hides inside a Branch. Sitting down happens at once, the rest is kept back until the whole party in this level sits.
static float g_aside; // how far from the first level's starting spot I have been put
static bool g_sat; static std::vector<u8*> g_held,g_inBranch; static std::map<u64,ULONGLONG> g_satAt;
static u8* g_ring; static ULONGLONG g_satSince, g_rose; static bool g_rising, g_letGo; static std::vector<u8*> g_bound; // g_ring: the zone that seated me; g_bound: elements that hold my controls
static void ForgetSeats(){ g_visionAt=g_back=0; g_alone=false; g_sat=g_rising=g_letGo=false; g_aside=0; g_ring=0; g_rose=0; g_held.clear(); g_inBranch.clear(); g_satAt.clear(); g_bound.clear(); }
static std::map<u32,void*> g_virtual; // functions the mod has replaced in the class tables
static bool Updates(u8* e,u32 rva){ void* f=*(void**)(*(u8**)e+0x10); if(f==(void*)(B+rva)) return true; auto i=g_virtual.find(rva); return i!=g_virtual.end()&&f==i->second; } // the kind of an element, by its own function or the mod's in its place
static int Standing(u8* game){ // how many of the party are in my level and not seated yet
    u8* barn=P(game,0x1e0); int lv=*(int*)(barn+0x14),n=0; ULONGLONG now=GetTickCount64(); u64 f[3]; int c=party::Friends(f);
    for(int i=0;i<c;i++){ bool in=false; if(Linked(barn,f[i])) in=*(int*)(barn+0x64)==lv; else if(Slot* s=SlotOf(f[i])) in=s->have&&now-s->last<5000&&*(int*)(s->sh+0x64)==lv;
        auto a=g_satAt.find(f[i]); if(in&&(a==g_satAt.end()||now-a->second>4000)) n++; } return n; }
static void TellSeat(u8* game,u8 how){ // 0 = not seated, 1 = seated, 2 = everybody sits, the vision begins
    u8 b[sizeof(Head)+1]; Head h=MakeHead(mSat,game); memcpy(b,&h,sizeof h); b[sizeof h]=how; u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) party::Send(f[i],b,sizeof b,true); }
static void Begin(){ if(g_held.empty()) return; std::vector<u8*> go; go.swap(g_held); Log("[multi] everybody sits: the vision begins"); g_visionAt=GetTickCount64(); g_back=0; g_alone=false; for(u8* e:go) (*(void(***)(void*))e)[5](e); }
// While others are still to come, a push of the stick makes me stand up again. What seated me is made ready to do it once more: elements are
// started once (+0xa = may still start), and the zone (+0x62 = I am inside) reacts only after I have left it and come back.
template<class F> static void EachStep(u8* list,int deep,F f){ if(list) for(u64 i=0;i<*(u64*)(list+0x10)&&i<16;i++){ u8* e=Fn<u8*>(0xc2bd0,(void*)(*(u8***)(list+8))[i]); if(!e) continue; f(e); if(deep&&Updates(e,0x15be60)) EachStep(P(e,0x48),deep-1,f); } }
static bool Bound(u8* game){ // does the altar still hold my controls: SetDudeIMParams with no steering, no jump and no song, "for ever" (+0x6c seconds)
    u8* tb=P(game,0x258); for(u32 i=0,n=*(u32*)(tb+0x4008);i<n&&i<2048;i++){ u8* t=*(u8**)(tb+8+i*8); if(t&&t[9]&&Updates(t,0x17d770)&&*(float*)(t+0x6c)>1e5f&&t[0x4c]&&*(float*)(t+0x48)==0&&t[0x4e]&&!t[0x4d]&&t[0x52]&&!t[0x51]) return true; } return false; }
static void StandUp(u8* game){
    u8* moves=P(game,0x1e0)+LOCAL+0xa390; Fn<void>(0xae650,moves); Fn<void>(0xaea60,moves,(const char*)"StopMed"); g_sat=false; g_rising=true; g_rose=GetTickCount64(); g_held.clear(); g_inBranch.clear(); g_bound.clear();
    EachStep(P(g_ring,0x50),2,[](u8* e){ if(Updates(e,0x15be60)) e[0xa]=1; else if(Updates(e,0x16f000)&&P(e,0xd8)) EachStep(P(e,0xd8),1,[](u8* x){ if(Updates(x,0x15be60)) x[0xa]=1; }); else if(Updates(e,0x17d770)&&e[9]) g_bound.push_back(e); });
    g_ring[9]=g_ring[0xa]=g_ring[0x62]=1; /* not +8 = "just started": that forgets that I am inside */ TellSeat(game,0); Log("[multi] standing up from the altar"); }
static void Rise(u8* game){ // the controls come back when the movement is over
    ULONGLONG t=GetTickCount64()-g_rose; bool busy=false; for(int i=0;i<16;i++) busy|=(P(game,0x1e0)+LOCAL)[0xa390+0x64a8+0x28*i+0x25]!=0; if(t<300||(busy&&t<4000)) return;
    g_rising=false; for(u8* e:g_bound){ e[9]=0; *(float*)(e+0xc4)=0; } g_bound.clear(); Log("[multi] up after %llu ms",t); }
static void SatIn(u8* game,u64 who,int sat){
    if(sat) g_satAt[who]=GetTickCount64(); else g_satAt.erase(who); if(sat!=2) return; if(g_sat){ Begin(); return; }
    if(!g_ring||GetTickCount64()-g_rose>4000) return; Log("[multi] the vision began as I stood up: back to my place"); // our messages crossed
    g_rising=false; g_rose=0; g_ring[0xa]=0; EachStep(P(g_ring,0x50),0,[](u8* e){ if(e[0xa]) (*(void(***)(void*))e)[5](e); }); }
static void Nothing(void*){}
static u8* KeepBack(u8* e){ // hand the game an element that does nothing instead
    static void* none[32]; static struct { void** table; u8 rest[0x100]; } empty; for(auto& x:none) x=(void*)Nothing; empty.table=none; g_held.push_back(e); return (u8*)&empty; }
static u8* AltarStep(void* o){ // one step of the list of the place I have just reached
    u8* e=Fn<u8*>(0xc2bd0,o); if(!g_loaded||!g_game) return e; if(!g_sat) Log("[multi] seated at the altar, %d still to come",Standing(g_game)); if(!g_sat){ g_satSince=GetTickCount64(); g_letGo=false; } g_sat=true;
    if(Updates(e,0x178c30)) return e; if(!Updates(e,0x15be60)) return KeepBack(e);
    if(u8* k=P(e,0x48)) for(u64 i=0;i<*(u64*)(k+0x10)&&i<16;i++){ u8* in=Fn<u8*>(0xc2bd0,(void*)(*(u8***)(k+8))[i]); if(!Updates(in,0x178c30)) g_inBranch.push_back(in); } return e; }
static u8* BranchStep(void* o){ u8* e=Fn<u8*>(0xc2bd0,o); auto i=std::find(g_inBranch.begin(),g_inBranch.end(),e); if(i==g_inBranch.end()) return e; g_inBranch.erase(i); return KeepBack(e); }
static float* Where(u64 who); static void Apart(u8* game);
static void SeatFrame(u8* game){ Apart(game);
    if(g_loaded&&g_rising) Rise(game); if(!g_loaded||!g_sat) return; static ULONGLONG told, push; ULONGLONG now=GetTickCount64(); if(now-told>500){ told=now; TellSeat(game,1); }
    if(g_held.empty()) return; if(!Standing(game)){ TellSeat(game,2); Begin(); return; }
    float* stick=(float*)(P(game,0x40)+0x9f0); float pull=stick[0]*stick[0]+stick[1]*stick[1]; /* "move" from stick and keyboard together; the traveller's own copy (barn+0x30) stays 0 while seated */ if(pull<.04f) g_letGo=true;
    if(pull<.3f||!g_letGo||!g_ring||now-g_satSince<2500) push=now; else if(now-push>200) StandUp(game); } // whoever still pushes from walking in must let go first
// The ring of light at an altar has room for two. Its figures are the same at every altar (P_Disc of size 0.83 and 1.12, P_Beam of 0.81): they are
// made wider while the level's figures are created, and the zone that seats a traveller grows as much.
static const float WIDER=1.5f;
static void* Figure(void* o,void* res,const char* mesh,const char* shader,float* m){
    bool disc=!strcmp(mesh,"P_Disc"),beam=!strcmp(mesh,"P_Beam"); if(disc||beam){ float n=sqrtf(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]); auto is=[&](float x){ return fabsf(n-x)<.02f; };
        if(disc?is(.83f)||is(1.115f):is(.81f)){ for(int i=0;i<12;i++) if(disc||i<4||i>7) m[i]*=WIDER; Log("[multi] altar light made wider at %.1f %.1f %.1f",m[12],m[13],m[14]); } }
    return Fn<void*>(0x9d1e0,o,res,mesh,shader,m); }
static u8* g_zone;
static bool Seats(u8* list,int deep){ // does this list lead to an altar's place?
    if(list) for(u64 i=0;i<*(u64*)(list+0x10)&&i<16;i++){ u8* e=Fn<u8*>(0xc2bd0,(void*)(*(u8***)(list+8))[i]); if(!e) continue; if(Updates(e,0x16f000)){ if(P(e,0xd8)&&*(u64*)(P(e,0xd8)+0x10)) return true; } else if(deep&&Updates(e,0x15be60)&&Seats(P(e,0x48),deep-1)) return true; } return false; }
// "Metal under the feet" (SetDudeIMParams +0x79) is given to the partner by a region that looks for the partner (+0x61): each traveller has it by their own place.
static void Metal(u8* t){
    if(!g_loaded||!t[0x61]||!P(t,0x48)||!P(t,0x50)) return; u8* l=P(t,0x50); u8** e=(u8**)P(l,8); u64 n=*(u64*)(l+0x10); bool metal=false;
    for(u64 i=0;i<n&&i<16;i++){ u8* x=e[i]?Fn<u8*>(0xc2bd0,(void*)e[i]):0; if(x&&*(u8**)x==B+0x665818&&x[0x79]) metal=true; } if(!metal) return;
    for(auto& s:g_s) if(s.shown){ __declspec(align(16)) float at[4]; memcpy(at,s.d+0x2260,16); u8 odd=0; if(Fn<float>(0x166710,(void*)t,(void*)at,(void*)P(t,0x48),&odd)<.01f) s.d[0x1c71]=1; } }
// A zone further than 10 m away is looked at again only after (distance - 10) * 0.075 s, up to 3 s (+0x64). Whoever comes faster than 13 m/s can be past a thin zone by then: the 3 m wall that starts the
// rhythmic music in the sunny hall of the Canyon was missed in 1 of 4 passes at 20 m/s and in 3 of 4 at 25 m/s, and the calm piece before it played on (a player heard that, 2026-12-31). Four times as often: safe up to 53 m/s.
static void Zone(u8* t,u8* game){ static const bool old=getenv("JT_OLDZONES")!=0; Metal(t); bool could=t[0xa]!=0; float &wait=*(float*)(t+0x64),was=wait; g_zone=t; Fn<void>(0x166410,t,game); g_zone=0; if(!old&&wait>was&&wait>0) wait*=.25f; if(could&&!t[0xa]&&Seats(P(t,0x50),2)) g_ring=t; }
static float ZoneFar(void* self,float* at,u8* hulls,u8* odd){
    if(g_aside&&fabsf(at[0]-g_aside-238.01f)<6&&fabsf(at[2]-150.06f)<6) at[0]-=g_aside; // leaving the starting spot (one metre wide) ends the opening scene: my own place counts as that spot
    float d=Fn<float>(0x166710,self,at,hulls,odd); return g_zone&&d<.5f&&d>-.1f&&Seats(P(g_zone,0x50),2)?d-.42f:d; }
// Every level begins on one spot (InitLocalDude), and the marked places come seconds later or, in the Canyon, never: until then all stood
// inside one another. So each one begins in a row across the way they face, ordered by id. The first level has its own rule below.
static void StartSpot(u8* t,u8* game){
    Fn<void>(0x173590,t,game); if(!g_loaded||!strcmp((const char*)(game+0x1c02f0),"Level_Graveyard")) return; u64 f[3]; int c=party::Friends(f),rank=0; if(!c) return; for(int i=0;i<c;i++) rank+=f[i]<party::Self();
    // The order in the row is that of the places they walk to next: the third and fourth inside; on the mountain two and two.
    bool gorge=Mountain(game)&&c>1; static const float farOff[3][4]={{.5f,-.5f},{1,-1,0},{1.5f,-1.5f,.5f,-.5f}};
    float side=(gorge?(rank&1?-.6f:.6f):farOff[c-1][rank]*ROOM),back=gorge?(rank>1?BEHIND/2:-BEHIND/2):0; u8* d=P(P(game,0x1e0),0x18); float yaw=*(float*)(d+0x30); __declspec(align(16)) float p[4]; memcpy(p,d+0x10,16); memcpy(g_spawn,p,12);
    p[0]+=side*cosf(yaw)-back*sinf(yaw); p[1]+=.15f; p[2]-=side*sinf(yaw)+back*cosf(yaw);
    for(int at:{0x10,0x90,0x1bf0}) memcpy(d+at,p,16); Log("[multi] beginning in place %d of %d: %.1f %.1f %.1f",rank+1,c+1,p[0],p[1],p[2]); }
// The Canyon begins with a ride: each traveller is tied to a moving mark, and there are two marks, for the host and for the partner of a pair.
// Two pairs came down inside one another, so with three or more each one rides a little to the side of the mark. m = where to: place +0x10, turn +0x20.
static void Carried(void* t,u8* d,float* m,float dt){
    u64 f[3]; int c=g_loaded?party::Friends(f):0,rank=0; if(c<2){ Fn<void>(0x158fb0,t,d,m,dt); return; } for(int i=0;i<c;i++) rank+=f[i]<party::Self();
    float was[3]={m[4],m[5],m[6]},*q=m+8,x=1-2*(q[1]*q[1]+q[2]*q[2]),z=2*(q[0]*q[2]-q[3]*q[1]),n=sqrtf(x*x+z*z),side=(rank-c*.5f)*ROOM; if(n>1e-3f){ m[4]+=side*x/n; m[6]+=side*z/n; } Fn<void>(0x158fb0,t,d,m,dt); memcpy(m+4,was,12); }
// The first level begins on one spot for everybody: the others step aside, in a row beside the first.
static void Apart(u8* game){
    if(!g_loaded||g_sat||strcmp((const char*)(game+0x1c02f0),"Level_Graveyard")) return; float* me=(float*)(P(game,0x1e0)+0xc0); if(fabsf(me[0]-238.01f)>.4f||fabsf(me[2]-150.06f)>.4f) return;
    u64 f[3]; int c=party::Friends(f),rank=0; bool same=false; for(int i=0;i<c;i++){ rank+=f[i]<party::Self(); if(float* he=Where(f[i])) same|=fabsf(he[0]-me[0])<.4f&&fabsf(he[2]-me[2])<.4f; } if(!rank||!same||g_aside) return;
    static const float side[4]={0,1.3f,-1.3f,2.6f}; u8* d=P(game,0x1e0)+LOCAL; __declspec(align(16)) float p[4]={me[0]+side[rank],me[1],me[2],me[3]}; for(int at:{0x10,0x90,0x1bf0}) memcpy(d+at,p,16); memset(d+0x20,0,16); memset(d+0x1c00,0,16); g_aside=side[rank]; // as InitLocalDude (0x173590)
    Fn<void>(0x87880,(void*)(d+0x9b38)); Log("[multi] start place %d: %.1f %.1f %.1f",rank+1,p[0],p[1],p[2]); }
// Guardians. The host or the partner decides for a creature, and the rest follow through shared variables. Two pairs meant two different
// guardians fighting over the same variables, so with extra travellers the party's host alone decides for guardians. The game gives an
// attack two targets, marks fixed to the host and to the partner: for the others the first mark is lent to them for the test, whom the
// guardian has chosen is told to everybody, and the attack then follows a mark of our own that stays on that traveller.
struct Aim { u64 who; ULONGLONG when; bool told[N]; __declspec(align(16)) u8 mark[0x80]; }; static std::map<u32,Aim> g_aim; static std::vector<u8*> g_guards; static u8* g_attack;
static void Met(u8* game);
static bool AnyExtra(){ if(g_loaded) for(auto& s:g_s) if(s.shown) return true; return false; }
// Starting a rail or an attack marks its shared variable as changed in every copy. In a pair the one who follows tells only the one who
// decides, who does not listen; with more players the followers would disturb each other. So only the deciding copy may send these.
static std::vector<u8*> g_guardVars;
static void GuardVar(u8* v){ if(std::find(g_guardVars.begin(),g_guardVars.end(),v)==g_guardVars.end()) g_guardVars.push_back(v); }
// The same for every other creature (the small cloth ones that keep the travellers company, the carpets one rides): each pair used to have its own
// leader and so its own creatures, 10-40 m apart. Their variables: the place (0x66d2b8) and the state of a slow drift (0x66f4e8). The place at +0x90
// of element 0x66e9b8 is no creature's: there both sides of a pair write their own.
// A variable may lie at the very start of its memory with nothing before it (crash 2026-12-30): then it is no part of that element.
static bool CreatureVar(u8* v){ if(*(u8**)v==B+0x66d2b8){ u8* e=0; if(((u64)v&0xfff)>=0x90) e=*(u8**)(v-0x90); else if(!ReadProcessMemory(GetCurrentProcess(),v-0x90,&e,8,0)) e=0; return e!=B+0x66e9b8; } return *(u8**)v==B+0x66f4e8; }
static bool GuestVar(u8* v){ return std::find(g_guestVars.begin(),g_guestVars.end(),v)!=g_guestVars.end(); }
static bool IsGuardVar(u8* v){ if(!g_oldRelay&&CreatureVar(v)&&!GuestVar(v)) return AnyExtra(); return std::find(g_guardVars.begin(),g_guardVars.end(),v)!=g_guardVars.end()&&AnyExtra(); }
static bool NotMine(u8* v){ return IsGuardVar(v)&&!PartyHost(P(g_game,0x1e0)); }
static bool Mine(u8* v){ return IsGuardVar(v)&&PartyHost(P(g_game,0x1e0)); } // the deciding copy listens to nobody about its creatures
// "Are both here?" (IfInRegion). In the temple's tower and in the Cave the game starts the next event (the water rises) for everybody only when
// the partner stands near; when not, it cuts the partner off and lets the event happen in this copy alone. Good for strangers, but friends
// ended up in different worlds, so while any friend is in the level the event is always started for everybody and nobody is cut off.
static bool Has(u8* list,u32 type){ if(!list) return false; u8** e=(u8**)P(list,8); u64 n=*(u64*)(list+0x10); for(u64 i=0;i<n&&i<64;i++){ u8* x=e[i]?Fn<u8*>(0xc2bd0,(void*)e[i]):0; if(x&&*(u8**)x==B+type) return true; } return false; }
static void BothHere(u8* t,u8* game){
    u8* barn=P(game,0x1e0); u8* both=P(t,0x58); bool friends=AnyExtra()||(Linked(barn,party::GamePartner())&&*(int*)(barn+0x64)==*(int*)(barn+0x14));
    if(party::Active()&&friends&&!t[0x40]&&!t[0x70]&&!t[0x71]&&!t[0x72]&&both&&*(u64*)(both+0x10)&&Has(P(t,0x50),0x6635c8)&&Fn<bool>(0x150800,(void*)(barn+0xc0),(void*)P(t,0x48),1.f)){
        Log("[multi] event for everybody, though not all are near"); Fn<void>(0x150920,(void*)both); t[9]=0; return; }
    Fn<void>(0x172230,t,game); }
// ---- elements and modules that know one partner only ----
// Who has no pair (the odd one of three, or everybody at the start of the second level) counted as alone, and the level then took its way for a
// single traveller. For the time of such an element an extra traveller is lent to it as the partner: place, head and "is here".
static bool MateHere(u8* barn);
static int g_real=-1, g_others=-1; // while somebody is lent: is the real partner here? / whose the creature is, when the mod decides
// The game may bring the real partner in (+0xa2, only once) or take them away while somebody is lent. So a lent partner is marked 2, which the
// game takes for "here" as well, and the old value comes back only if nobody else has written meanwhile: otherwise the pair stays half made.
static u8 LendFlag(u8* barn){ return (u8)_InterlockedExchange8((char*)(barn+0xa2),2); }
static void LendBack(u8* barn,u8 here){ if(_InterlockedCompareExchange8((char*)(barn+0xa2),(char)here,2)!=2) Log("[multi] partner %s while another was lent",barn[0xa2]?"came":"left"); }
template<class F> static void Lend(u8* barn,Slot& s,F f){
    int real=g_real; if(real<0) g_real=MateHere(barn);
    u8 keep[0x20],head[16],gone=barn[0x1670c]; int level=*(int*)(barn+0x64); memcpy(keep,barn+0x14700,0x20); memcpy(head,barn+0x16950,16); u8 here=LendFlag(barn);
    barn[0x1670c]=0; *(int*)(barn+0x64)=*(int*)(barn+0x14); memcpy(barn+0x14700,s.d+0x10,0x20); memcpy(barn+0x16950,s.d+0x2260,16); f();
    LendBack(barn,here); barn[0x1670c]=gone; *(int*)(barn+0x64)=level; memcpy(barn+0x14700,keep,0x20); memcpy(barn+0x16950,head,16); g_real=real; }
static bool MateHere(u8* barn){ return (barn[0xa2]||barn[0xa4])&&!barn[0x1670c]&&*(int*)(barn+0x64)==*(int*)(barn+0x14); }
static float Gap2(const float* a,const float* b){ float r=0; for(int i=0;i<3;i++) r+=(a[i]-b[i])*(a[i]-b[i]); return r; }
static Slot* Nearest(u8* barn,const float* to,bool head){ // the extra traveller nearest to a point, if nearer than the game's partner
    if(!g_loaded||barn[0xa4]) return 0; Slot* best=0; float d=MateHere(barn)?Gap2((float*)(barn+(head?0x16950:0x14700)),to):1e30f;
    for(auto& s:g_s) if(s.shown){ float x=Gap2((float*)(s.d+(head?0x2260:0x10)),to); if(x<d){ d=x; best=&s; } } return best; }
template<u32 F> static void WithMate(void* m,u8* game){ // only when there is no partner
    u8* barn=P(game,0x1e0); Slot* s=MateHere(barn)?0:Nearest(barn,(float*)(barn+0xc0),false); if(s) Lend(barn,*s,[&]{ Fn<void>(F,m,game); }); else Fn<void>(F,m,game); }
template<u32 F> static void WithNearest(void* m,u8* game){ // whoever stands nearest to me
    u8* barn=P(game,0x1e0); Slot* s=Nearest(barn,(float*)(barn+0xc0),false); if(s) Lend(barn,*s,[&]{ Fn<void>(F,m,game); }); else Fn<void>(F,m,game); }
// Elements meant for the partner's figure (+0x48): first the same for every extra traveller, whose own barn has the game's layout.
template<u32 F> static void ForOthers(u8* t,u8* game){
    if(g_loaded&&t[0x48]) for(auto& s:g_s) if(s.shown){ u8 keep[0x70],*barn=P(game,0x1e0); memcpy(keep,t,0x70); *(int*)(s.sh+0x14)=*(int*)(barn+0x14); *(u8**)(game+0x1e0)=s.sh; Fn<void>(F,t,game); *(u8**)(game+0x1e0)=barn; memcpy(t,keep,0x70); }
    Fn<void>(F,t,game); }
static void Surf(void* t,u8* game){ if(g_loaded) for(auto& s:g_s) if(s.shown) Fn<void>(0x164860,t,(void*)0,s.d); Fn<void>(0x1647a0,t,game); }
static void Settings(u8* t,u8* game){ // two of the settings go to the partner's figure as well
    u8* zone=P(t,0xc8); if(g_loaded&&(!zone||Fn<bool>(0x150880,(void*)(P(game,0x1e0)+LOCAL),zone))) for(auto& s:g_s) if(s.shown){
        if(t[0x77]) s.d[0x1c6e]=t[0x76]; if(t[0xc0]) s.d[0x1e40]=t[0xc1]; }
    Fn<void>(0x17d770,t,game); }
static void Strand(u8* game,u8* strand,void* all){ // flying pieces of cloth go for the traveller who is nearest to them
    u8* barn=P(game,0x1e0); Slot* s=Nearest(barn,(float*)(strand+0x10),true); if(s&&Gap2((float*)(s->d+0x2260),(float*)(strand+0x10))<6.25f) Lend(barn,*s,[&]{ Fn<void>(0x25c380,game,strand,all); }); else Fn<void>(0x25c380,game,strand,all); }
// The glow at the edge of the picture that shows where the partner is: one for every traveller. +0x10 brightness, +0x14 switched off for this frame.
// The game keeps pictures on the screen by name and a second one of the same name replaces the first, so every traveller's glow has its own.
static const char* g_glowName;
static void GlowPicture(const char* name,void* pic,void* at,void* a,void* b,void* c,void* d,bool e){ Fn<void>(0x27fc80,g_glowName?g_glowName:name,pic,at,a,b,c,d,e); }
static void EdgeGlow(u8* m,u8* game){
    static __declspec(align(16)) u8 mine[N][0x20]; u8 off=m[0x14]; Fn<void>(0x219630,m,game); u8* barn=P(game,0x1e0);
    for(int i=0;i<N;i++){ u8* h=mine[i]; if(!g_loaded||!g_s[i].shown||barn[0xa4]){ *(float*)(h+0x10)=0; continue; } h[0x14]=off; static const char* name[]={"rDude1","rDude2","rDude3"}; static_assert(N<=3,"names"); g_glowName=name[i]; Lend(barn,g_s[i],[&]{ Fn<void>(0x219630,h,game); }); g_glowName=0; } }
// Sand on the body and robe, and the dust when it falls off. State of one traveller: 0x530 bytes, figure at +0, two effects at +0x400 and +0x490,
// +0x484 and +0x514 effect on, +0x520 joints of the figure looked up.
__declspec(align(64)) static u8 g_dust[N][0x540]; static u8* g_dustOf[N][2];
struct Trail; static void TrailsEnd();
static void DustEnd(){ TrailsEnd(); for(int i=0;i<N;i++){ if(P(g_dust[i],0)) Fn<void>(0x217470,(void*)g_dust[i]); memset(g_dust[i],0,0x540); } }
static void DustInit(u8* m,u8* game){
    Fn<void>(0x217120,m,game); DustEnd(); for(int i=0;i<N;i++) if(g_s[i].d){ u8* o=g_dust[i]; *(u8**)o=g_s[i].d;
        Fn<void>(0x112fc0,(void*)P(game,0xb0),(void*)(o+0x400),"DudeSandDot"); Fn<void>(0x112fc0,(void*)P(game,0xb0),(void*)(o+0x490),"DudeSandSmoke"); } }
static void DustUpdate(u8* m,u8* game){ // the game's own partner last: the robes of all others share these values
    u8* barn=P(game,0x1e0); for(int i=0;i<N;i++){ u8 *o=g_dust[i],*d=P(o,0); if(!d) continue; if(!g_loaded||!g_s[i].shown||barn[0xa4]){ o[0x484]=o[0x514]=0; continue; }
        u8* at[2]={P(d,0x168),P(d,0x210)}; if(memcmp(at,g_dustOf[i],16)){ memcpy(g_dustOf[i],at,16); o[0x520]=0; } Lend(barn,g_s[i],[&]{ Fn<void>(0x215ec0,(void*)o,game); }); }
    Fn<void>(0x2171e0,m,game); }
// Cameras widen the picture so that the partner stays in it. Here it is whoever is nearest; another one only when clearly nearer, or the picture would sway.
static Slot* CamMate(u8* barn){
    static int now=-1; if(!AnyExtra()||barn[0xa4]){ now=-1; return 0; } float* me=(float*)(barn+0xc0); float d[N+1]; for(int i=0;i<N;i++) d[i]=g_s[i].shown?Gap2((float*)(g_s[i].d+0x10),me):1e30f;
    d[N]=MateHere(barn)?Gap2((float*)(barn+0x14700),me):1e30f; int best=0; for(int i=1;i<=N;i++) if(d[i]<d[best]) best=i; if(now<0||d[now]>1e29f||d[best]*2<d[now]) now=best; return now<N?&g_s[now]:0; }
template<u32 F> static u64 Cam(void* c,u8* at,u64 x,u64 y){ u8* barn=P(at,0x50); u64 r=0; Slot* s=CamMate(barn); if(s) Lend(barn,*s,[&]{ r=Fn<u64>(F,c,at,x,y); }); else r=Fn<u64>(F,c,at,x,y); return r; }
// Creatures choose between me and the partner by distance: with the one who is nearest to the creature as the partner, every copy chooses the same traveller.
static float* At(u8* c){ return (float*)(P(c,0x10)+0x10); }
static void** FishFriend(void* a,void** out,u8* game,u8* c,u64 e,u64 f){
    u8* barn=P(game,0x1e0); void** r; Slot* s=Nearest(barn,At(c),true); if(!s) return Fn<void**>(0x19fc70,a,out,game,c,e,f);
    Lend(barn,*s,[&]{ r=Fn<void**>(0x19fc70,a,out,game,c,e,f); }); if(out[0]==(void*)(barn+REMOTE)) out[0]=s->d; return r; }
// The small companions (Crea_DogFish). Whoever leads one tells the partner what it does now in seven kinds of message, some with a mark "it is about you":
// the call that charges the scarf, whom it flies to, whom it lifts. With one leader for the whole party the messages go to everybody and name the traveller,
// and "the partner" of a companion is, in every copy, the traveller it has to do with (the leader chooses the nearest when the companion is idle, state 8).
static const u32 FISH[7]={0x66e140,0x66e0f0,0x66df60,0x66e050,0x66e0a0,0x66dfb0,0x66e000}; static const int ABOUT[7]={0x18,0x18,0,0,0,0x1c,0};
#pragma pack(push,1)
struct FishMsg { Head h; u64 who; u8 kind, body[0x30]; };
#pragma pack(pop)
static std::map<u8*,u64> g_fishMate; static std::map<u8*,u8*> g_fishOf; static u64 g_fishNow; // state: the traveller; creature: its state
static bool FishSay(u8* q,u64* ev){ // instead of putting it into the queue for the partner
    u8* m=(u8*)ev[2]; int k=0; while(k<7&&*(u8**)m!=B+FISH[k]) k++; if(!g_fishNow||k==7) return Fn<bool>(0x10ba80,q,ev);
    FishMsg t; t.h=MakeHead(mFish,g_game); t.who=g_fishNow; t.kind=(u8)k; memcpy(t.body,m+0x10,0x30); u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) party::Send(f[i],&t,sizeof t,true);
    u32& n=*(u32*)(q+0x8200); *(u32*)(q+0x8000+n*4)=(u32)((m-q)>>8); n++; return true; } // its buffer goes back at once
static void FishIn(u8* game,u64 from,const u8* p){
    FishMsg t; memcpy((u8*)&t,p-sizeof(Head),sizeof t); if(PartyHost(P(game,0x1e0))||from!=g_leader||t.kind>=7) return;
    __declspec(align(16)) u8 m[0x100]={}; *(u8**)m=B+FISH[t.kind]; *(u16*)(m+8)=0x101; m[0xa]=1; memcpy(m+0x10,t.body,0x30);
    u32 no=*(u32*)(m+0x10),el=*(u32*)(m+0x14); u8* tb=P(game,0x258); if(el>=*(u32*)(tb+0x4008)) return; u8* e=*(u8**)(tb+8+(u64)el*8); if(!e||*(u8**)e!=B+0x66ddb8||!P(e,0x98)||no>=*(u64*)(P(e,0x48)+0x10)) return;
    if(int at=ABOUT[t.kind]){ u64 who=m[at]?t.who:from; g_fishMate[P(e,0x98)+no*0x2a0]=who; m[at]=who==party::Self(); }
    u8* v=P(game,0x260); u8 ready=v[0x2013]; v[0x2013]=1; Fn<void>((u32)(P(B+FISH[t.kind],0x10)-B),(void*)m,game); v[0x2013]=ready; }
static void Fish(u8* e,u8* game,u8* c,u8* st,void* x){
    u8* barn=P(game,0x1e0); auto own=[&]{ Fn<void>(0x1a0090,e,game,c,st,x); }; if(g_oldRelay||!AnyExtra()||barn[0xa4]||!c||!P(c,0x10)||c[0x1258]){ own(); return; }
    g_fishOf[c]=st; bool lead=PartyHost(barn); u64 mate=party::GamePartner(); u64& who=g_fishMate[st]; Slot* s=who?SlotOf(who):0; bool here=(s&&s->shown)||(who&&who==mate&&MateHere(barn));
    if(lead&&(!here||*(int*)(st+0xcc)==8)){ s=Nearest(barn,At(c),true); who=s?s->who:mate; } if(s&&!s->shown) s=0;
    u8& up=P(game,0x180)[0x11db4]; u8 was=up; if(lead){ up=1; g_fishNow=who; } if(s) Lend(barn,*s,own); else own(); if(lead){ up=was; g_fishNow=0; } }
// The short flight up to a traveller (start and every frame): a companion flies to the one it has to do with; when the leader's own traveller is the
// target, that is the leader for all who follow; else to whoever is nearest.
template<u32 F> static void Kiss(u8* t,u8* game){
    u8 *barn=P(game,0x1e0),*l=P(t,0x48),*c=l&&*(u64*)(l+0x10)?**(u8***)(l+8):0; Slot* s=0; bool said=false;
    if(!g_oldRelay&&AnyExtra()&&c&&!c[0x1258]){ auto f=g_fishOf.find(c); auto m=f==g_fishOf.end()||t[0x73]?g_fishMate.end():g_fishMate.find(f->second); if(m!=g_fishMate.end()&&m->second){ said=true; s=SlotOf(m->second); }
        else if(t[0x73]&&!t[0x72]&&t[0x70]&&!PartyHost(barn)){ said=true; s=SlotOf(g_leader); } if(s&&!s->shown) s=0; }
    if(!said) s=c&&P(c,0x10)?Nearest(barn,At(c),true):0; if(s) Lend(barn,*s,[&]{ Fn<void>(F,t,game); }); else Fn<void>(F,t,game); }
static void Rider(void* r,u8* game,u8* c,void* st){ // on a rail: fast or slow, depending on how far the partner is
    u8* barn=P(game,0x1e0); Slot* s=Nearest(barn,(float*)(c+0x110),false); if(s) Lend(barn,*s,[&]{ Fn<void>(0x1b1110,r,game,c,st); }); else Fn<void>(0x1b1110,r,game,c,st); }
// A creature that lifts a traveller. The game gives it to me or to the partner, whoever's copy leads the creature; when it lifts somebody of
// another pair, both would be wrong. It belongs to whoever is nearest to it, and stays with that one while it lifts.
static std::map<u32,std::pair<u64,ULONGLONG>> g_lift; static void LiftIn(u32 id,u64 who){ g_lift[id]=std::make_pair(who,GetTickCount64()); }
static void Boost(u8* t,u8* game,u8* c,u8* st){
    u8* barn=P(game,0x1e0); if(!AnyExtra()||barn[0xa4]){ Fn<void>(0x19be80,t,game,c,st); return; } struct Hold { int who; ULONGLONG when; }; static std::map<u8*,Hold> held; Hold& h=held[st]; ULONGLONG now=GetTickCount64();
    bool gone=h.who<N?!g_s[h.who].shown:h.who==N&&!MateHere(barn); if(!h.when||now-h.when>500||gone){ float* p=At(c),d=Gap2((float*)(barn+0x2310),p); h.who=N+1; if(MateHere(barn)){ float x=Gap2((float*)(barn+0x16950),p); if(x<d){ d=x; h.who=N; } }
        for(int i=0;i<N;i++) if(g_s[i].shown){ float x=Gap2((float*)(g_s[i].d+0x2260),p); if(x<d){ d=x; h.who=i; } } Log("[multi] creature lifts %s",h.who>N?"me":h.who==N?"the partner":"another traveller");
        if(PartyHost(barn)){ u64 who=h.who>N?party::Self():h.who==N?party::GamePartner():g_s[h.who].who; u32 id=*(u32*)(t+0x10)|RIDE; Head m=MakeHead(mAim,game); u8 b[sizeof(Head)+12]; memcpy(b,&m,sizeof m); memcpy(b+sizeof m,&id,4); memcpy(b+sizeof m+4,&who,8); ToExtras(game,b,sizeof b); u64 p=party::GamePartner(); if(Linked(barn,p)) party::Send(p,b,sizeof b,true); } }
    auto said=g_lift.find(*(u32*)(t+0x10)); if(said!=g_lift.end()&&now-said->second.second<3000&&!PartyHost(barn)){ u64 w=said->second.first; int k=w==party::Self()?N+1:Linked(barn,w)?N:-1; for(int i=0;i<N;i++) if(g_s[i].shown&&g_s[i].who==w) k=i;
        if(k>=0&&k!=h.who){ h.who=k; Log("[multi] creature lifts %s, says the host",k>N?"me":k==N?"the partner":"another traveller"); } said->second.second=now; }
    h.when=now; g_others=h.who<=N; if(h.who<N) Lend(barn,g_s[h.who],[&]{ Fn<void>(0x19be80,t,game,c,st); }); else Fn<void>(0x19be80,t,game,c,st); g_others=-1; }
// The trail in the snow on the Summit: the level has one effect for me and one for the partner. Effect: +0x20 place, +0x74 size, +0x84 on; in a level object it begins at +0x10.
struct Trail { __declspec(align(16)) u8 fx[0x90]; bool on; }; static Trail g_trail[N];
static void TrailOff(Trail& r){ // take it out of the list of its kind, as 0x217470 does
    if(r.on){ u8 *kind=P(r.fx,0),*next=P(r.fx,8),*prev=P(r.fx,0x10); if(kind){ *(u8**)(prev?prev+8:kind)=next; *(u8**)(next?next+0x10:kind+8)=prev; } } memset(&r,0,sizeof r); }
static void TrailsEnd(){ for(auto& r:g_trail) TrailOff(r); }
static u8* TrailOf(u8* t,u8* game){ u8* l=P(t,0x48); return g_loaded&&l&&*(u64*)(l+0x10)==1&&!strcmp((const char*)(game+0x1c02f0),"Level_Summit")?Fn<u8*>(0xc28d0,**(void***)(l+8)):0; }
static void TrailPlace(u8* t,u8* game){
    Fn<void>(0x18cc70,t,game); u8* o=t[0x50]?0:TrailOf(t,game); if(!o) return; u8* barn=P(game,0x1e0);
    for(int i=0;i<N;i++){ Trail& r=g_trail[i]; Slot& s=g_s[i]; if(!s.shown||barn[0xa4]){ TrailOff(r); continue; }
        if(!r.on){ memcpy(r.fx+0x20,o+0x30,0x64); memcpy(r.fx+0x20,s.d+0x10,16); Fn<void>(0x112fc0,(void*)P(game,0xb0),(void*)r.fx,"BoonTailSummit"); r.on=true; Log("[multi] trail for traveller %d",i); }
        u8 keep[16]; memcpy(keep,o+0x30,16); memcpy(o+0x30,r.fx+0x20,16); Lend(barn,s,[&]{ Fn<void>(0x18cc70,t,game); }); memcpy(r.fx+0x20,o+0x30,16); memcpy(r.fx+0x50,o+0x30,16); memcpy(o+0x30,keep,16); r.fx[0x84]=1; } }
static void TrailSize(u8* t,u8* game){ // stronger the faster they go
    Fn<void>(0x174510,t,game); u8* o=t[0x70]?0:TrailOf(t,game); if(!o) return; u8* barn=P(game,0x1e0); float keep=*(float*)(o+0x84);
    for(int i=0;i<N;i++) if(g_trail[i].on&&g_s[i].shown){ Lend(barn,g_s[i],[&]{ Fn<void>(0x174510,t,game); }); *(float*)(g_trail[i].fx+0x74)=*(float*)(o+0x84); } *(float*)(o+0x84)=keep; }
// Whoever finds a symbol with a full scarf lets it fly on, and the game tells the partner: now everybody. A symbol: +0x460 in use, +0x434 bit 3 on its way, +0x74 time at the traveller.
static void Symbols(void* m,u8* game){
    u8* q=P(game,0x1b0)+0x10; static bool held[512]; bool any=AnyExtra(); if(any) for(int i=0;i<512;i++){ u8* o=q+i*0x470; held[i]=o[0x460]&&!(o[0x434]&8)&&*(float*)(o+0x74)>0; } Fn<void>(0x220420,m,game); if(!any) return;
    for(int i=0;i<512;i++) if(held[i]&&*(float*)(q+i*0x470+0x74)==0){ u8 b[sizeof(Head)+12]; Head h=MakeHead(mDrop,game); memcpy(b,&h,sizeof h); memcpy(b+sizeof h,P(P(game,0x1e0),0x18)+0x10,12); ToExtras(game,b,sizeof b); Log("[multi] symbol let go"); } }
static void SymbolIn(u8* game,const u8* p){ /* +0x10 place, +0x20 "at the partner" instead */ __declspec(align(16)) u8 t[0x30]={}; memcpy(t+0x10,p,12); u8 &on=P(game,0x260)[0x2013],was=on; on=1; Fn<void>(0x1490c0,(void*)t,game); on=was; /* the game does nothing without a pair */ Log("[multi] symbol from another traveller"); }
// A symbol of the level belongs to whoever walks up to it, and stays for the others. The game shows its partner the burst of light (and no more): now everybody sees it.
// Symbols lie in game+0x1c0, 0x80 bytes each from +0x10, count +0x1010, number +0x88. Only a number that is in the list may be shown, the game reads a null pointer otherwise.
static void Found(u8* syms,u8* fx,u64 a,u64 b,u64 c,u32 id,u8 mine,u8 again){
    Fn<void>(0x13ce20,syms,fx,a,b,c,id,mine,again); if(!g_loaded||!g_game||!party::Active()) return;
    struct { Head h; u32 id; } m; m.h=MakeHead(mFound,g_game); m.id=id; ToExtras(g_game,&m,sizeof(Head)+4); Log("[multi] symbol %u found",id); }
// The signs then fly to the finder. For "somebody else" the game has one pair of emitters (+0x1028 flying, +0x1030 landing) and leads them to its partner: here to whoever found it.
static u64 g_finder;
static void FoundByMate(u8* syms,u8* fx,u64 a,u64 b,u64 c,u32 id,u8 mine,u8 again){ g_finder=0; Fn<void>(0x13ce20,syms,fx,a,b,c,id,mine,again); }
static void FxPlace(void* all,u8* e,void* a,void* b,void* c,u8* barn){
    Fn<void>(0xc48d0,all,e,a,b,c,barn); if(!g_finder||!g_loaded||!g_game) return; u8* y=P(g_game,0x1c0); if(!y||(e!=P(y,0x1028)&&e!=P(y,0x1030))) return; Slot* s=SlotOf(g_finder); if(!s||!s->shown) return;
    __declspec(align(16)) float m[16]; float* at=(float*)(s->d+0x10); if(e[0xd4]) if(u8* j=Fn<u8*>(0x263990,(void*)(s->d+0x160),(void*)m,(const char*)(e+0xd4))) at=(float*)(j+0x30);
    if(e[0xc2]) for(int i=0;i<3;i++) ((float*)(e+0x30))[i]=at[i]+((float*)(e+0xa0))[i]; if(e[0xc4]) memcpy(e+0x60,at,12); }
static void FoundIn(u8* game,u64 who,u32 id){
    u8* s=P(game,0x1c0); for(u32 i=0,n=*(u32*)(s+0x1010);i<n&&i<32;i++) if(*(u32*)(s+0x88+i*0x80)==id){ g_finder=who; Fn<void>(0x13ce20,s,P(game,0x250),(u64)0,(u64)0,(u64)0,id,(u8)0,(u8)0); Log("[multi] symbol %u found by another traveller",id); return; } }
// Swimming and the glow under water: the game sets them for the two it knows.
static void Disconnect(u8* t,u8* game){ // levels part two strangers when one goes far ahead or sits at an altar. Friends stay together: the cut also lost the event that lights the altar. The credits still part.
    u64 f[3]; if(party::Active()&&party::Friends(f)&&strcmp((const char*)(game+0x1c02f0),"Level_Credits")){ t[9]=0; Log("[multi] the level wanted to part the pair: no"); return; } Fn<void>(0x177450,t,game); }
static void Hijack(u8* t,u8* game){ // the first level is meant for one: it puts the partner's figure away for good, at its start (1e8 s) and again in the vision (499987 s).
    // A party that begins anew together must see each other: the first is dropped, the second ends with the vision, when the altar gives the controls back.
    u64 f[3]; float dur=*(float*)(t+0x48); if(dur>1e5f&&party::Active()&&party::Friends(f)&&!strcmp((const char*)(game+0x1c02f0),"Level_Graveyard")){
        static bool held; held=false; if(dur<1e7f&&g_ring) EachStep(P(g_ring,0x50),2,[](u8* e){ if(Updates(e,0x17d770)&&e[9]) held=true; });
        if(!held){ t[9]=0; Log("[multi] first level: the partner stays in sight"); return; } }
    if(g_back){ t[9]=0; return; } // the vision is behind us: nobody is taken away any more
    Fn<void>(0x170cd0,t,game); if(!t[0x4c]&&t[9]){ if(GetTickCount64()-g_taken>1000&&party::Active()) Log("[multi] this scene is for one: the others are hidden"); g_taken=GetTickCount64(); } }
static void Swim(u8* t,u8* game){
    Fn<void>(0x1569a0,t,game); u8* mark=P(t,0x48); if(!mark||!g_loaded) return; float top=*(float*)(mark+0x14)-0.5f;
    for(auto& s:g_s) if(s.shown){ float h=*(float*)(s.d+0x14)-top; if(h<0) s.d[0x1df0]=1; *(float*)(s.d+0x1e20)=top; h=1-fabsf(h)*0.5f; *(float*)(s.d+0x1df4)=h<0?0:h; } }
static void WaterGlow(u8* t,u8* game){
    bool off=t[0x64]!=0; u8* mark=P(t,0x48); float y=off||!mark?0:*(float*)(mark+0x14),k=off?0:*(float*)(t+0x60);
    if(g_loaded&&P(t,0x50)) for(auto& s:g_s) if(s.shown) ((void(*)(u8*,u8*,u8*,float,float))(B+0x17ee50))(t,s.d,0,y,k); Fn<void>(0x17edd0,t,game); }
static void ForgetGuards(){ g_fishMate.clear(); g_fishOf.clear(); g_aim.clear(); g_guards.clear(); g_guardVars.clear(); g_attack=0; }
static void Guard(u8* c){ if(c&&std::find(g_guards.begin(),g_guards.end(),c)==g_guards.end()){ g_guards.push_back(c); Log("[multi] guardian %p",c); } }
static bool OthersCreature(u8* c,u8* barn){ // replaces 0x9b5e0: is this creature moved by another copy?
    if(AnyExtra()&&std::find(g_guards.begin(),g_guards.end(),c)!=g_guards.end()) return !PartyHost(barn);
    if(g_others>=0) return g_others!=0; if(!g_oldRelay&&!c[0x1258]&&AnyExtra()) return !PartyHost(barn); if(g_real==0||!barn[0xa2]||barn[0x1670c]||*(int*)(barn+0x64)!=*(int*)(barn+0x14)) return false; return (c[0x1258]!=0)==(barn[8]!=0); }
static float* Where(u64 who){ u8* barn=P(g_game,0x1e0); if(who==party::Self()) return (float*)(barn+0xc0); if(Linked(barn,who)) return (float*)(barn+0x14700); Slot* s=who?SlotOf(who):0; return s&&s->shown?(float*)(s->d+0x10):0; }
static u8* Mark(u32 id,u8* like){ auto i=g_aim.find(id); if(i==g_aim.end()||!i->second.who) return like; float* p=Where(i->second.who); if(!p) return like; u8* m=i->second.mark; memcpy(m,like,0x80); memcpy(m+0x10,p,12); m[0x40]=1; return m; }
static void AimIn(u32 id,u64 who){ g_aim[id].who=who; g_aim[id].when=GetTickCount64(); Log("[multi] guardian attack %u goes for %llu",id,who); }
static bool Near3(float* a,float* b){ float d=0; for(int i=0;i<3;i++) d+=(a[i]-b[i])*(a[i]-b[i]); return d<9; }
static u8* PickTarget(u8* a,void* world){ // whom does the guardian see?
    u8* m=Fn<u8*>(0x19aa90,a,world); if(!AnyExtra()||!P(a,0x60)||!*(u64*)(P(a,0x60)+0x10)) return m;
    u8* first=Fn<u8*>(0x9c370,**(void***)(P(a,0x60)+8)); u64 mate=party::GamePartner(),who=0; float* me=Where(party::Self()),*he=Linked(P(g_game,0x1e0),mate)?Where(mate):0; float* at=(float*)((m?m:first)+0x10);
    if(Near3(at,me)) who=party::Self(); if(he&&Near3(at,he)&&!(who&&*(u32*)(a+0xe4)==(P(g_game,0x1e0)[8]?0u:1u))) who=mate; if(!who) return m; // a fixed mark, not a traveller
    if(!m){ who=0; u8 keep[0x40]; memcpy(keep,first+0x10,0x40); for(auto& s:g_s) if(s.shown&&!who){ memcpy(first+0x10,s.d+0x10,12); first[0x40]=1; if(Fn<u8*>(0x19aa90,a,world)==first) who=s.who; } memcpy(first+0x10,keep,0x40); if(!who) return 0; m=first; }
    u32 id=*(u32*)(a+0x10); Aim& g=g_aim[id]; if(g.who&&Where(g.who)&&GetTickCount64()-g.when<500) return Mark(id,m); // it looks several times before the attack starts: stay with the first choice
    if(g.who==who) g.when=GetTickCount64(); else { AimIn(id,who); struct { Head h; u32 id; u64 who; } t; memset(&t,0,sizeof t); t.h=MakeHead(mAim,g_game); u8 b[sizeof(Head)+12]; memcpy(b,&t.h,sizeof(Head)); memcpy(b+sizeof(Head),&id,4); memcpy(b+sizeof(Head)+4,&who,8);
        u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) party::Send(f[i],b,sizeof b,true); }
    return Mark(id,m); }
static u8* AimMark(void* o){ u8* m=Fn<u8*>(0x9c370,o); return g_attack&&AnyExtra()?Mark(*(u32*)(g_attack+0x10),m):m; }
static bool IsGuard(u8* c){ return std::find(g_guards.begin(),g_guards.end(),c)!=g_guards.end(); }
static bool RailVars(u8* r){ bool any=false; u8* k=P(r,0x48); if(k&&P(r,0xd0)&&!g_guards.empty()) for(u64 i=0;i<*(u64*)(k+0x10);i++) if(IsGuard(*(*(u8***)(k+8)+i))){ any=true; if(r[0x71]) GuardVar(P(r,0xd0)+i*0xb0); } return any; }
static void RailStart(u8* r,u8* game){ bool g=RailVars(r); Fn<void>(0x1b0d00,r,game); if(g) Log("[multi] guardian rail %u starts, running %d",*(u32*)(r+0x10),r[0x41]); }
static void RailUpdate(u8* r,u8* game){ u8 on=r[0x41]; bool g=on&&RailVars(r); Fn<void>(0x1b0e60,r,game); if(g&&!r[0x41]) Log("[multi] guardian rail %u ends",*(u32*)(r+0x10)); }
static void AttackStart(u8* a,u8* game){ GuardVar(a+0xd0); Guard(P(a,0x48)); memset(g_aim[*(u32*)(a+0x10)].told,0,sizeof(bool)*N); g_attack=a; Fn<void>(0x1986f0,a,game); g_attack=0; Log("[multi] guardian attack %u starts on %llu, state %u",*(u32*)(a+0x10),g_aim[*(u32*)(a+0x10)].who,*(u32*)(a+0xac)); }
static void AttackUpdate(u8* a,u8* game){ Guard(P(a,0x48)); if(P(a,0xb0)&&AnyExtra()) Mark(*(u32*)(a+0x10),P(a,0xb0)); g_attack=a; Fn<void>(0x198a90,a,game); g_attack=0; }
static void AttackChoice(u8* h,u8* game){ Guard(P(h,0x48)); Fn<void>(0x19b1d0,h,game); }
static void GuardUpdate(u8* b,u8* game){ if(u8* k=P(b,0x48)) for(u64 i=0;i<*(u64*)(k+0x10)&&i<16;i++) Guard((*(u8***)(k+8))[i]); Fn<void>(0x1bdd90,b,game); }
// Every copy decides only whether its own traveller was hit and tells the others; judging by eye, copies disagreed about somebody who stood close by.
static void HitIn(u32 id,u64 who){ Slot* s=SlotOf(who); if(s) g_aim[id].told[s-g_s]=true; }
static void AttackHit(u8* a,u8* me,u8* he,void* at,void* fx,void* snd){ // flags +0xf8 and +0xf9: already hit me, the partner
    u8 was=a[0xf8]; Fn<void>(0x19a560,a,me,he,at,fx,snd); if(!g_loaded) return; u32 id=*(u32*)(a+0x10); Aim& g=g_aim[id]; u8 f8=a[0xf8],f9=a[0xf9];
    if(f8&&!was){ Log("[multi] guardian hits me"); u8 b[sizeof(Head)+12]; Head h=MakeHead(mAim,g_game); u32 hit=id|HIT; u64 who=party::Self(); memcpy(b,&h,sizeof h); memcpy(b+sizeof h,&hit,4); memcpy(b+sizeof h+4,&who,8); ToExtras(g_game,b,sizeof b); }
    u8* c=P(a,0x48); if(!c) return; float keep[3]; memcpy(keep,c+0x110,12);
    for(int i=0;i<N;i++) if(g_s[i].shown&&g.told[i]){ g.told[i]=false; a[0xf8]=1; a[0xf9]=0; memcpy(c+0x110,g_s[i].d+0x10,12); Fn<void>(0x19a560,a,me,g_s[i].d,at,fx,snd); memcpy(c+0x110,keep,12); Log("[multi] guardian hits %llu, shown %d",g_s[i].who,a[0xf9]); }
    a[0xf8]=f8; a[0xf9]=f9; }
static void AttackPull(u8* a,u8* he){ Fn<void>(0x19a960,a,he); if(g_loaded) for(auto& s:g_s) if(s.shown) Fn<void>(0x19a960,a,s.d); } // the light pulls at the scarf
// The storm on the mountain: a copy without a partner always decides for itself and tells the others, so the odd one of three had its own wind
// and disturbed the rest. For the time of the update it is treated as having a partner, that is as one who follows.
static void Wind(u8* w,u8* game){
    u8* barn=P(game,0x1e0); if(barn[0xa2]||!AnyExtra()||PartyHost(barn)){ AsParty<0x18ac60>(w,game); return; }
    u8 gone=barn[0x1670c]; int level=*(int*)(barn+0x64); u8 here=LendFlag(barn); barn[0x1670c]=0; *(int*)(barn+0x64)=*(int*)(barn+0x14);
    AsParty<0x18ac60>(w,game); LendBack(barn,here); barn[0x1670c]=gone; *(int*)(barn+0x64)=level; }
static void LinkUpdate(u8* m,u8* game){
    Fn<void>(0x2155f0,m,game); if(!g_loaded) return; u8* me=P(game,0x1e0)+LOCAL; float dt=*(float*)(P(game,0x68)+0x10);
    u8 a=me[0x50],b=me[0x51],c=me[0x1df8]; bool own=a!=0,flash=false; u8* e=P(P(game,0x240),8); u64 id=Fn<u64>(0xac380); while(e&&(*(u64(***)(void*))e)[1](e)!=id) e=P(e,8);
    for(auto& s:g_s){ Touch& t=g_touch[&s-g_s]; if(!t.me.fx[0]) continue; if(!s.shown){ LinkReset(t); continue; }
        u8 energy[0x80]={}; if(e) memcpy(energy,e,0x60); // the function also books energy for two characters: keep that away from the real pair
        Fn<void>(0x23d7a0,dt,me,s.d,(void*)&t.me,(void*)&t.them,&t.t[0],&t.t[1],&t.t[2],&t.t[3],&t.was[0],&t.was[1],(u64)0,(u64)0,(void*)P(game,0x1b8),(void*)P(game,0x150),(void*)energy,(void*)P(game,0xf0),(void*)P(game,0x110),(void*)P(game,0xd0),(void*)P(game,0x178));
        a|=me[0x50]; b|=me[0x51]; c|=me[0x1df8]; flash|=t.me.flash>0; }
    me[0x50]=a; me[0x51]=b; me[0x1df8]=c; LinkSide* mine=(LinkSide*)(m+0x28);
    if(flash) Fn<void>(0x23cf70,(void*)mine->fx[0],me,(u8)1);
    if(a&&!own){ for(int k=1;k<3;k++) Fn<void>(0x23cf70,(void*)mine->fx[k],me,(u8)1); Fn<void>(0x1468e0,(void*)P(game,0x150),mine->hum,1.f,0.5f); } }
// Cloth outside the picture is skipped. With one remote player that never mattered, but when one of several remote robes is
// skipped the others are drawn with wrong data (sand coloured). So robes and scarves of the others (elements 4, 5) always count as visible.
// The caller keeps values in registers a normal function may change, so this is a hand-made stub: element number is at [r14].
static bool PatchVisible(){
    const u8 code[]={0x41,0x8B,0x06, 0x83,0xE0,0xFE, 0x83,0xF8,0x04, 0x75,0x03, 0xB0,0x01, 0xC3}; // if((*r14&~1)==4) return true; else go on to the original
    if(!Near()) return false; u8* t=g_near+2048; memcpy(t,code,sizeof code); Jump(t+sizeof code,B+0x85bd0);
    u8* s=B+0x8a171; if(s[0]!=0xE8||s+5+*(int*)(s+1)!=B+0x85bd0){ Log("[multi] unexpected code at 8a171"); return false; }
    DWORD o; VirtualProtect(s,5,PAGE_EXECUTE_READWRITE,&o); *(int*)(s+1)=(int)(t-(s+5)); VirtualProtect(s,5,o,&o); FlushInstructionCache(GetCurrentProcess(),s,5); return true; }
// The game's own crash (1e03d9, seen on the Summit with four, 27.12.2026): cloth looks for points that touch each other in a grid of 8x8x8 cells laid
// around the piece. The main thread may move the piece along with its traveller meanwhile; a small crumpled piece then has points outside the
// grid, and what is read for "cell 8" is another number. The cell is now kept inside wherever it is worked out. xmm15 is 0 there.
static bool PatchGrid(){
    if(getenv("JT_NOGRID")) return true; if(!Near()) return false; u8* c=g_near+3968;
    struct Site { u32 at; int n; u8 was[9]; int m; u8 now[32]; int k79[2]; } sites[]={ // k79: where the address of the game's four 7.9 (68c7d0) goes
        {0x1dfc5f,6,{0x0F,0x5D,0xDE,0x0F,0x28,0xCB},10,{0x0F,0x5D,0xDE, 0x41,0x0F,0x5F,0xDF, 0x0F,0x28,0xCB},{0,0}},
        {0x1e007b,9,{0x44,0x0F,0x59,0xC7,0x44,0x0F,0x29,0x45,0x20},21,{0x44,0x0F,0x59,0xC7, 0x44,0x0F,0x5D,0x05,0,0,0,0, 0x45,0x0F,0x5F,0xC7, 0x44,0x0F,0x29,0x45,0x20},{8,0}},
        {0x1e01fa,8,{0x41,0x0F,0x59,0xF0,0x41,0x0F,0x59,0xC8},30,{0x41,0x0F,0x59,0xF0, 0x41,0x0F,0x59,0xC8, 0x0F,0x5D,0x35,0,0,0,0, 0x0F,0x5D,0x0D,0,0,0,0, 0x41,0x0F,0x5F,0xF7, 0x41,0x0F,0x5F,0xCF},{11,18}}};
    for(auto& s:sites) if(memcmp(B+s.at,s.was,s.n)){ Log("[multi] unexpected code at %x",s.at); return false; }
    for(int i=0;i<4;i++) if(((float*)(B+0x68c7d0))[i]!=7.9f){ Log("[multi] unexpected number at 68c7d0"); return false; }
    for(auto& s:sites){ u8 *t=c,*w=B+s.at; memcpy(t,s.now,s.m); for(int k:s.k79) if(k) *(int*)(t+k)=(int)(B+0x68c7d0-(t+k+4)); c=t+s.m; *c++=0xE9; *(int*)c=(int)(w+s.n-(c+4)); c+=4;
        DWORD o; VirtualProtect(w,s.n,PAGE_EXECUTE_READWRITE,&o); memset(w,0x90,s.n); w[0]=0xE9; *(int*)(w+1)=(int)(t-(w+5)); VirtualProtect(w,s.n,o,&o); FlushInstructionCache(GetCurrentProcess(),w,s.n); }
    return true; }
static bool Virtual(u32 rva,void* hook){ // replace a virtual function in the class tables
    auto nt=(IMAGE_NT_HEADERS*)(B+((IMAGE_DOS_HEADER*)B)->e_lfanew); auto sec=IMAGE_FIRST_SECTION(nt); int n=0;
    for(int i=0;i<nt->FileHeader.NumberOfSections;i++) if(!memcmp(sec[i].Name,".rdata",6)) for(u64 *q=(u64*)(B+sec[i].VirtualAddress),*e=(u64*)((u8*)q+(sec[i].Misc.VirtualSize&~7));q<e;q++) if(*q==(u64)(B+rva)){
        DWORD o; VirtualProtect(q,8,PAGE_READWRITE,&o); *q=(u64)hook; VirtualProtect(q,8,o,&o); n++; }
    g_virtual[rva]=hook; if(n!=1) Log("[multi] virtual %x found %d times",rva,n); return n>0; }

static LONG CALLBACK Crash(EXCEPTION_POINTERS* e){ // name the place of a crash in the log (tests with JT_DUMP: save a dump too)
    auto r=e->ExceptionRecord; if(r->ExceptionCode!=0xC0000005&&r->ExceptionCode!=0xC0000374&&r->ExceptionCode!=0x80000003) return EXCEPTION_CONTINUE_SEARCH; static LONG n; if(InterlockedIncrement(&n)>5) return EXCEPTION_CONTINUE_SEARCH;
    HMODULE m=0; char f[MAX_PATH]=""; GetModuleHandleExA(6,(LPCSTR)r->ExceptionAddress,&m); GetModuleFileNameA(m,f,sizeof f); char* s=strrchr(f,'\\');
    Log("[crash] at %s+%llx %s %llx, thread %u",s?s+1:"?",(u64)r->ExceptionAddress-(u64)m,r->ExceptionInformation[0]?"writing":"reading",(u64)r->ExceptionInformation[1],GetCurrentThreadId());
    { CONTEXT c=*e->ContextRecord; std::string t; for(int i=0;i<14&&c.Rip;i++){ u64 base=0; auto fn=RtlLookupFunctionEntry(c.Rip,&base,0); char x[32]; sprintf_s(x," %s%llx",base==(u64)B?"":"~",base?c.Rip-base:c.Rip); t+=x; // the calls that led here; ~ marks other modules
        if(fn){ void* hd=0; u64 est=0; RtlVirtualUnwind(0,base,c.Rip,fn,&c,&hd,&est,0); } else { if(IsBadReadPtr((void*)c.Rsp,8)) break; c.Rip=*(u64*)c.Rsp; c.Rsp+=8; } } Log("[crash] calls:%s",t.c_str()); }
    if(!GetEnvironmentVariableA("JT_DUMP",0,0)) return EXCEPTION_CONTINUE_SEARCH; char dir[MAX_PATH]="",no[8]=""; GetEnvironmentVariableA("JT_DIR",dir,sizeof dir); GetEnvironmentVariableA("JT_INSTANCE",no,sizeof no); sprintf_s(f,"%s\\crash%s.dmp",dir,no);
    HMODULE h=LoadLibraryA("dbghelp.dll"); auto w=h?(BOOL(WINAPI*)(HANDLE,DWORD,HANDLE,int,void*,void*,void*))GetProcAddress(h,"MiniDumpWriteDump"):0;
    HANDLE o=CreateFileA(f,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);
    #pragma pack(push,4)
    struct X{ DWORD t; EXCEPTION_POINTERS* e; BOOL c; } y={GetCurrentThreadId(),e,FALSE};
    #pragma pack(pop)
    if(w) w(GetCurrentProcess(),GetCurrentProcessId(),o,0x2|0x1000|0x4,&y,0,0); CloseHandle(o); Log("[crash] dump saved"); return EXCEPTION_CONTINUE_SEARCH; }
// Character resources are declared for two players ("instanceLimit = 2"). Growing them later goes through broken game
// code, so raise the declared numbers in memory before the game parses them.
static bool RaiseLimits(){
    static const char* names[]={"BlendNinja","MeshDudeLocal","MeshDudeRemote","MeshDudeLocalFrozen","MeshDudeRemoteFrozen","OcclusionPlayer","OcclusionPlayerMSAA"};
    const int N=sizeof names/sizeof*names; int done=0; bool seen[N]={};
    auto nt=(IMAGE_NT_HEADERS*)(B+((IMAGE_DOS_HEADER*)B)->e_lfanew); auto sec=IMAGE_FIRST_SECTION(nt);
    for(int i=0;i<nt->FileHeader.NumberOfSections;i++) if(!memcmp(sec[i].Name,".data",6)){ char* p=(char*)B+sec[i].VirtualAddress; char* e=p+sec[i].SizeOfRawData-1024;
        for(;p<e&&(p=(char*)memchr(p,'r',e-p));p++){ if(memcmp(p,"resource \"",10)) continue; char* q=(char*)memchr(p+10,'"',40); if(!q||memcmp(q,"\" \"",3)) continue; q+=3;
            for(int k=0;k<N;k++){ size_t n=strlen(names[k]); if(seen[k]||memcmp(q,names[k],n)||q[n]!='"') continue;
                for(char* c=q;c<q+900&&*c!='\n';c++) if(!memcmp(c,"instanceLimit = ",16)){ if(c[16]<'5'&&(c[17]<'0'||c[17]>'9')) c[16]='5'; seen[k]=true; done++; break; } } } }
    for(int k=0;k<N;k++) if(!seen[k]) Log("[multi] resource %s not found",names[k]); Log("[multi] raised %d resource limits",done); return done==N; }
// The sound engine mixes 320 sounds at once (setSoftwareChannels, 0x2bde3c). Every traveller keeps about fifty loops running all the time (steps, cloth, sliding), silent ones too, also while hidden: the plain game
// has 170 to 230 sounds, with the extra travellers there are 330 to 520. FMOD then drops and brings back sounds in every moment. The list itself has 1024 places (0x2bdfd7), so all of them are mixed.
// Which music began, and where, for the log: a player heard "the wrong music" in the Canyon (2026-12-31), and nothing told what it was. The music of a level is a set of flat emitters; both ways a sound begins
// lead through 0x2b6fc0 (sound: +0x18 bank, +0x21 name).
static void Music(u8* sound,u8 on){
    Fn<void>(0x2b6fc0,sound,on); if(strncmp((char*)sound+0x18,"LvlMus",6)||!g_loaded||!g_game) return; u8* barn=P(g_game,0x1e0); if(!barn) return; float* at=(float*)(barn+LOCAL+0x10);
    Log("[music] %.24s at %.0f %.0f %.0f%s",(char*)sound+0x21,at[0],at[1],at[2],*(u32*)(sound+0x1a0)>1?"":" (waits or failed)"); }
static bool RaiseVoices(){ static const u8 was[]={0xBA,0x40,0x01,0,0}; u8* p=B+0x2bde3c; if(memcmp(p,was,5)){ Log("[multi] unexpected code at 2bde3c"); return false; }
    const char* t=getenv("JT_VOICES"); u32 n=t?atoi(t):1024; DWORD o; VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&o); memcpy(p+1,&n,4); VirtualProtect(p,5,o,&o); FlushInstructionCache(GetCurrentProcess(),p,5); return true; }
// The level's objects are kept in one list of 1024 places (0x10d0 bytes each) that nobody checks. The Canyon, the Cave and the Mountain fill
// over 1000 of them, and every traveller, song and scarf symbol takes one more, so extra travellers ran over the end. The list gets
// 64 more places: everything behind it moves, so each instruction that names those offsets is changed - all of them or none.
static bool GrowObjects(){
    static const struct{ u32 at; u8 low; } t[]={
        {0x9f08a,0x10},{0x9f091,0x20},{0x9f098,0x28},{0x9f09f,0x30},{0x9f0a6,0x18},{0x9f0b3,0x38},{0x9f0b9,0x40},{0x9f0c1,0x50},{0x9f0c8,0x58},{0x9f0cf,0x60},{0x9f0d6,0x48},{0x9f0df,0x68},
        {0x9f10c,0x48},{0x9f118,0x18},{0x9f129,0x10},{0x9f156,0x70},{0x9f1a0,0x50},{0x9f27d,0x10},{0x9f2a6,0x10},{0x9f5fe,0x68},{0x9f620,0x68},{0x9f720,0x10},{0x9f7a1,0x10},{0x9f84d,0x10},
        {0x9f975,0x10},{0x9f9d9,0x10},{0x9f9ed,0x10},{0x9fa13,0x10},{0x9fc01,0x70},{0x9fc2c,0x70},{0x9fc3a,0x70},{0xa3f4a,0x10},{0xa3f94,0x10},{0xced42,0x10},{0xd13d2,0x70},{0xd13e0,0x70},
        {0xd6adb,0x70},{0xd6ae7,0x18},{0xd6afd,0x38},{0xd6b06,0x38},{0xd8d94,0x48},{0xd8dbc,0x68},{0xd8dc5,0x68},{0xd9e1a,0x10},{0xd9e55,0x10},{0xd9e5e,0x10},{0x12aa1e,0x10},{0x13cc08,0x10},
        {0x13cc27,0x10},{0x13f722,0x10},{0x13f784,0x10}};
    const u32 more=64; for(auto& x:t) if(*(u32*)(B+x.at)!=0x434000u+x.low){ Log("[multi] object list: unexpected code at %x",x.at); return false; }
    if(*(u32*)(B+0x9f061)!=1024||*(u32*)(B+0x9f122)!=1024){ Log("[multi] object list: unexpected size"); return false; }
    auto add=[](u32 at,u32 v){ DWORD o; VirtualProtect(B+at,4,PAGE_EXECUTE_READWRITE,&o); *(u32*)(B+at)+=v; VirtualProtect(B+at,4,o,&o); FlushInstructionCache(GetCurrentProcess(),B+at,4); };
    for(auto& x:t) add(x.at,more*0x10d0); add(0x9f061,more); add(0x9f122,more); return true; }
static float* Where(u64 who); // g_seated: when the level last led me to a marked place (altar, level start)
static float Flat(const float* a,const float* b){ return sqrtf((a[0]-b[0])*(a[0]-b[0])+(a[2]-b[2])*(a[2]-b[2])); }
// Stones with a sign (at altars, on the way) light up when a traveller is near: 0xe45b0 measures only me and the game's partner, so every screen
// showed another number of lit stones. The same measure for the others: full light within near, none beyond far; +0xa8 -> +0x28: all or nothing.
static void Stones(u8* barn,float dt,u8* dudes,u64 a,u64 b,u64 c,u64 d,u64 e){
    if(g_loaded) for(u32 i=0,n=*(u32*)(barn+0x4038);i<n&&i<2048;i++){ u8* g=P(barn,0x38+i*8); if(!g||!g[0xa0]||g[0xa1]||!P(g,0xa8)) continue; // +0xa1: switched off
        for(auto& s:g_s) if(s.shown){ float k=*(float*)(g+0x4c),near_=*(float*)(B+0xff9428)*k,span=*(float*)(B+0xfd5fe8)*k-near_,v[3],l=0; for(int j=0;j<3;j++){ v[j]=((float*)(g+0x90))[j]-((float*)(s.d+0x10))[j]; l+=v[j]*v[j]; }
            float x=fabsf(span)<1e-5f?0:1-(sqrtf(l)-near_)/span; x=x<0?0:x>1?1:x; if(*(int*)(P(g,0xa8)+0x28)&&x<1) x=0; if(!(x>0)) continue;
            float hold=*(float*)(B+0xf17448); if(*(float*)(g+0x44)<x) *(float*)(g+0x44)=x; if(*(float*)(g+0x40)<hold) *(float*)(g+0x40)=hold; g[0x35]=1; } }
    Fn<void>(0xe45b0,barn,dt,dudes,a,b,c,d,e); }
// A guest appears beside the friend who invited them. The host says when that is safe: they have been on the ground for a second (dude +0x57 = in the air; walking and sliding are fine) and are not where
// the level has seated them (altars, visions). The place is one the host has just walked over, two metres back, so there is ground.
static void Beside(u8* game,ULONGLONG now,ULONGLONG calm){
    float* me=(float*)(P(game,0x1e0)+0xc0); struct Step{ float p[3]; }; static std::vector<Step> trail; static float at[3],seat[3]; static ULONGLONG since,seated,tried,flew; static int tries; static bool up;
    // The Summit: its white opening leads everybody by itself for some 85 s up to the place where the flight begins (207 155 -4); after that all fly or float there, hardly anybody stands.
    bool summit=!strcmp((const char*)(game+0x1c02f0),"Level_Summit"),air=me[0]!=me[0]||(((u8*)me)[0x47]&&!summit); if(calm<200) up=false; if(summit&&me[1]>150&&me[2]<10) up=true; if(air||(summit&&!up)) flew=now;
    if(calm<200){ trail.clear(); since=now; tries=0; memcpy(at,me,12); memcpy(seat,me,12); }
    if(seated!=g_seated||now-g_seated<3000){ seated=g_seated; memcpy(seat,me,12); }
    if(Flat(at,me)>.3f||fabsf(at[1]-me[1])>.3f){ since=now; memcpy(at,me,12); if(!air&&(trail.empty()||Flat(trail.back().p,me)>.5f)){ Step s; memcpy(s.p,me,12); trail.push_back(s); if(trail.size()>40) trail.erase(trail.begin()); } }
    bool still=now-since>1000; float spot[3]={me[0]+.7f,me[1],me[2]}; for(size_t i=trail.size();i--;) if(Flat(trail[i].p,me)>=2){ if(Flat(trail[i].p,me)<4&&fabsf(trail[i].p[1]-me[1])<1.5f) memcpy(spot,trail[i].p,12); break; }
    party::SetSpot(now-flew>1000&&calm>2000&&(Flat(seat,me)>2||g_visionDone>g_seated)?spot:0);
    u64 host=party::HostToReach(); if(!host||!g_game||(summit&&!up)) return; float* he=Where(host); if(he&&Flat(he,me)<15&&fabsf(he[1]-me[1])<15){ Log("[multi] beside the host"); party::AtHost(); return; }
    float to[4]={0,0,0,1}; if(calm<4000||(!still&&calm<15000)||now-tried<4000||!party::SpotOfHost(to)) return; // the level's own opening steps come first
    float gap=Flat(to,me); if(++tries>3){ Log("[multi] could not get to the host"); party::AtHost(); return; }
    Log("[multi] host is %.0f m away, going there: %.1f %.1f %.1f",gap,to[0],to[1],to[2]); to[1]+=.6f; tried=now; u8* d=P(game,0x1e0)+LOCAL; memcpy(d+0x10,to,16); memset(d+0x20,0,16); *(u32*)(d+0xcc)=0; Fn<void>(0x87880,(void*)(d+0x9b38)); } // as the game's own DebugTeleport (0xabad0), only not in front of the camera
// A guest goes to the level of the friend who invited them. 0x21aa70 is the game's menu module, called every frame, also in play:
// +0x21 the journey has begun (0: title menu); 0x403e290 = -2 fades an open menu out, title or pause, as after any choice. From the title menu we do what "Continue"
// does (read the save into the traveller, close the menu), but with the friend's level.
static const char* const names[]={"Graveyard","Barrens","Desert","Canyon","Cave","Ruins","Mountain","Summit","Credits"};
// The first one who walks into the light at a level's end, or into one of the doors to the levels, takes everybody along. The game's own way
// out is an element (ChangeLevel, 0x15c350): name +0x48, save +0x68, seconds until saving +0x6c and leaving +0x70, seconds passed +0x78.
// The others get one of ours that does the same with their own traveller, so their progress is saved as well.
__declspec(align(16)) static u8 g_exit[0x80]; static u8* g_ownExit; static int g_exitTo=-1; static u64 g_lead; static bool g_follow, g_playing; static ULONGLONG g_followed;
// "Companions Met Along The Way", after the credits: the game lists only those it paired itself. Its list (saved with the journey, emptied by "Begin") starts at
// net+0x11f60: count +0x600, for each name +0x40, seconds together +0x74, sign +0x78 (0x3c bytes each), and +0x400 name again with the Steam id at +0x18 (0x20 each).
// Names are cut to 23 bytes, and the game knows a companion by that cut name, so ours are cut the same way. The game counts the time with its own partner only, here it is counted
// with everybody seen. After the list, for good: a hash of the name of everybody ever met (+0x60c, count +0xa0c, at most 256); ten of them are achievement 11 (0x150f70 looks).
const char* (*multi::NameOf)(uint64_t);
static void Met(u8* game){
    u8* t=P(game,0x180)+0x11f60; u32& n=*(u32*)(t+0x600); if(!g_playing||n>16||!multi::NameOf) return;
    float dt=*(float*)(P(game,0x68)+0xc); if(!(dt>0&&dt<1)) dt=0;
    // The game's own partner as well: it writes them down only when the two connect, so they were lost when a party that was connected already began anew.
    u8* barn=P(game,0x1e0); struct { u64 who; u8* d; } all4[N+1]; int c=0; for(auto& s:g_s) if(s.shown) all4[c++]={s.who,s.d}; bool own=barn[0xa2]&&party::GameConnected()&&party::GamePartner(); if(own) all4[c++]={party::GamePartner(),barn+REMOTE};
    for(int j=0;j<c;j++){ auto& s=all4[j]; bool pair=own&&j==c-1;
        bool known=false; for(u32 i=0;i<n;i++) if(*(u64*)(t+0x418+i*0x20)==s.who){ known=true; if(!pair||i!=*(u32*)(t+0x604)) *(float*)(t+0x74+i*0x3c)+=dt; break; } if(known) continue; const char* name=multi::NameOf(s.who); if(!name||!*name) continue;
        u8 id[0x20]={}; memcpy(id,name,(std::min)(strlen(name),(size_t)23)); *(u64*)(id+0x18)=s.who; u32 i=n;
        if(n<16) n++; else { i=16; for(u32 k=0;k<16;k++) if(k!=*(u32*)(t+0x604)&&(i==16||*(float*)(t+0x74+k*0x3c)<*(float*)(t+0x74+i*0x3c))) i=k; }
        u8* e=t+0x40+i*0x3c; memset(e,0,0x3c); memcpy(e,id,24); *(u32*)(e+0x38)=*(u32*)(s.d+0x74); memcpy(t+0x400+i*0x20,id,0x20); Log("[multi] companion %u: %s",i,name);
        u32 hash=0x1505,&all=*(u32*)(t+0xa0c),*list=(u32*)(t+0x60c); for(int k=0;id[k];k++) hash=hash*33+(u32)(int)(char)id[k]; if(all>256) continue; bool met=false; for(u32 k=0;k<all;k++) met|=list[k]==hash;
        if(!met&&all<256){ list[all++]=hash; Fn<void>(0x150f70,P(game,0x180)); } } }
// A name on that screen: whole from Steam, narrower if it would run into the next column. The game's letters are one byte each, so other alphabets are drawn by the mod.
static void NameText(u8* font,const char* text,float x,float y,float size,u32 colour){
    u8* t=P(g_game,0x180)+0x11f60; int i=(int)((text-(char*)(t+0x40))/0x3c); u32 n=*(u32*)(t+0x600); const char* full=i>=0&&i<16&&multi::NameOf?multi::NameOf(*(u64*)(t+0x418+i*0x20)):0;
    if(full&&*full&&strcmp(full,"[unknown]")) text=full; float wide=*(float*)(font+0x13640), room=x<-.5f&&n>4?.84f:wide-x-.05f; bool plain=true; for(const char* p=text;*p;p++) plain&=*p>=32&&*p<127;
    if(!plain){ menu::Name(i,text,x,y,size,room,(colour>>24)/255.f,wide); return; }
    char b[256]; int k=0; for(const char* p=text;*p&&k<253;p++){ if(*p=='<'||*p=='\\') b[k++]='\\'; b[k++]=*p; } b[k]=0; // '<' would start a picture's name
    float w=0; const char* q=b; while(u8* g=Fn<u8*>(0x26f760,font,&q)) w+=*(float*)(g+0x20)*size; if(w>room) size*=room/w; Fn<void>(0x26eaa0,font,(const char*)b,x,y,size,colour); }
static void ForgetFades();
static void ForgetExit(){ ForgetFades(); g_ownExit=0; g_exitTo=-1; g_follow=false; }
// The last walk into the light is everybody's own: there nobody is taken along. The game parts the pair in the credits, so who arrives later would lose
// the achievement for one companion all the way (9). Whether it is earned is asked when the friend goes, and kept until the own walk ends; 7 is for
// ending the journey in company. 0x189b00 is the game's own element: number +0x48, keep until the next journey begins +0x4c; the list is at 0x3cb7950.
static bool g_owed;
// Achievement 9, the same companion most of the way (over 0.8 of the time of the levels from the Canyon on, as in the game): in a party any friend who is still in it counts, not
// only the one the game has as its partner at this moment.
static bool Faithful(u8* game){
    u64 f[3]; int c=party::Friends(f); u8 *t=P(game,0x180)+0x11f60,*d=P(game,0x170); u32 n=*(u32*)(t+0x600); if(n>16) return false; float best=0,all=0; for(int i=0;i<5;i++) all+=*(float*)(d+0x468+i*0x158);
    for(u32 i=0;i<n;i++) for(int k=0;k<c;k++) if(*(u64*)(t+0x418+i*0x20)==f[k]) best=(std::max)(best,*(float*)(t+0x74+i*0x3c)); Log("[multi] longest companion %.0f s of %.0f s",best,all); return best>0&&best>.8f*all; }
static void Trophy(u8* t,u8* game){
    u64 f[3]; if(*(int*)(t+0x48)!=9||t[0x4d]||!g_loaded||!party::Active()||!party::Friends(f)){ Fn<void>(0x189b00,t,game); return; }
    t[0xa]=0; if(!Faithful(game)) return; int &n=*(int*)(B+0x3cb79d0),*list=(int*)(B+0x3cb7950); for(int i=0;i<n&&i<24;i++) if(list[i]==9) return; if(n>=0&&n<24) list[n++]=9; }
// Achievement 10, sitting together for a while: 0x219150 looks at the game's partner only. The same questions for everybody else: both have the pose "Med" and stand still
// (+0x1e50), heads nearer than 20 m, no scene is playing. Seconds needed, metres and the number are the game's own (0x3763b50, 0x3763b4c, 0x3763b54), +0x14: given.
static void Meditate(u8* m,u8* game){
    Fn<void>(0x219150,m,game); static float together; if(m[0x14]||!g_loaded){ together=0; return; } u8 *barn=P(game,0x1e0),*me=barn+LOCAL; bool sit=false;
    auto still=[](u8* d){ const char* pose=Fn<const char*>(0xaedd0,(void*)(d+0xa390)); return pose&&!strcmp(pose,"Med")&&*(float*)(d+0x1e50)>=.5f; };
    if(!barn[0x54]&&!barn[0xa4]&&still(me)) for(auto& s:g_s) if(s.shown&&still(s.d)&&Gap2((float*)(s.d+0x2260),(float*)(me+0x2260))<powf(*(float*)(B+0x3763b4c),2)) sit=true;
    together=sit?together+*(float*)(P(game,0x68)+0xc):0; if(together<=*(float*)(B+0x3763b50)) return;
    m[0x14]=1; Log("[multi] sat together"); Fn<void>(0x2ba140,*(int*)(B+0x3763b54)); }
// The exit of the Cave gives achievement 4 (scarf never torn, decided at the altar) by the same zone that leaves the level. Who is taken along never enters it.
// In the Barrens the zone of number 0 lies right before the gate, so there it is the same.
// Number 0 is for crossing the bridge that is NOT complete: with the third part the level shuts that zone off (EventOnCounterReached 0x168550: parts so far +0x50, needed +0x54).
// Handed out without asking, the friends got it for a finished bridge (real Steam, 2026-12-31). Who came in later may have missed parts, so the one who leaves tells what they count.
static bool Bridge(u8* game){ u8* tb=P(game,0x258); for(u32 i=0,n=(std::min)(*(u32*)(tb+0x4008),2048u);i<n;i++){ u8* t=*(u8**)(tb+8+i*8); if(t&&Updates(t,0x168550)&&*(int*)(t+0x54)==3&&*(int*)(t+0x50)>=3) return true; } return false; }
static void GiveAtExit(u8* game,int from,int to,bool built){
    bool kept=from==4&&to==5; if(!kept&&!(from==1&&to==2)) return; if(!kept&&(built||Bridge(game))){ Log("[multi] the bridge is complete, no achievement for it"); return; } __declspec(align(16)) u8 e[0x80]={}; e[9]=1; e[0x4d]=kept; Fn<void>(0x189b00,(void*)e,game); }
static bool Award(u8* game,int id,bool keep){
    int &n=*(int*)(B+0x3cb79d0),*list=(int*)(B+0x3cb7950),was=n; if(was<0||was>24) return false; for(int i=0;i<was;i++) if(list[i]==id) return true;
    __declspec(align(16)) u8 e[0x80]={}; e[9]=1; *(int*)(e+0x48)=id; e[0x4c]=1; Trophy(e,game); bool got=n>was; if(got&&!keep) n=was; return got; }
// The one who walks into the light sees the screen fade to black or white: elements of the level that start with the exit (HudAddElement 0x171100: picture +0x68,
// width +0x94, seconds in all +0x9c, fading in +0xa0; SetClearColor 0x17cb40). Those who come along got a hard cut instead, so the same ones are started there.
static std::vector<std::pair<u16,ULONGLONG>> g_fades; static size_t g_fadesSent;
static void ForgetFades(){ g_fades.clear(); g_fadesSent=0; }
static bool Covers(u8* t){ const char* pic=*(u64*)(t+0x80)>15?*(char**)(t+0x68):(char*)t+0x68; return (!strcmp(pic,"White")||!strcmp(pic,"Black"))&&*(float*)(t+0x94)>3.4f&&*(float*)(t+0xa8)>.9f; }
static void SendFades(u8* game){
    if(!g_ownExit||g_fadesSent>=g_fades.size()) return; u8 b[sizeof(Head)+32]; Head h=MakeHead(mFade,game); memcpy(b,&h,sizeof h); u32 n=sizeof h; ULONGLONG now=GetTickCount64();
    for(;g_fadesSent<g_fades.size();g_fadesSent++) if(now<g_fades[g_fadesSent].second&&n+2<=sizeof b){ memcpy(b+n,&g_fades[g_fadesSent].first,2); n+=2; } if(n==sizeof h) return;
    u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) party::Send(f[i],b,n,true); Log("[multi] the others see the screen fade too (%d)",(int)(n-sizeof h)/2); }
template<u32 F> static void Fade(u8* t,u8* game){
    if(t[9]&&(F==0x17cb40||Covers(t))){ if(F==0x171100) g_covered=GetTickCount64()+(ULONGLONG)(*(float*)(t+0xa0)*1000); if(!g_follow){ if(g_fades.size()>200) { g_fades.clear(); g_fadesSent=0; } g_fades.push_back({*(u16*)(t+0x10),GetTickCount64()+(ULONGLONG)(1000*(F==0x171100?(std::min)(*(float*)(t+0x9c),30.f):30.f))}); /* until when it lasts: on the mountain it starts 12 s before the exit */ } }
    Fn<void>(F,t,game); if(g_loaded&&party::Active()) SendFades(game); }
static void FadeIn(u8* game,const u8* p,const u8* e){
    if(!g_follow||g_exitTo<0) return; u8* tb=P(game,0x258); for(;p+2<=e;p+=2){ u16 i; memcpy(&i,p,2); u8* t=i<*(u32*)(tb+0x4008)?*(u8**)(tb+8+i*8):0; if(!t) continue; bool hud=Updates(t,0x171100); if(!hud&&!Updates(t,0x17cb40)) continue;
        if(hud){ if(!Covers(t)) continue; float left=*(float*)(g_exit+0x70)-*(float*)(g_exit+0x78)-.2f; *(float*)(t+0xa0)=(std::min)(*(float*)(t+0xa0),(std::max)(left,.3f)); } // be done before the level goes
        (*(void(***)(void*))t)[5](t); Log("[multi] the screen fades here too (%u)",i); } }
static const char TOGETHER[]="Journeying to the Next Level Together";
static void LeaveLevel(u8* t,u8* game){
    if(g_follow){ t[9]=0; return; } const char* n=*(u64*)(t+0x60)>15?*(char**)(t+0x48):(char*)t+0x48; int to=-1; for(int i=0;i<9;i++) if(!strncmp(n,"Level_",6)&&!strcmp(n+6,names[i])) to=i;
    u64 f[3]; int c=party::Friends(f); if(g_loaded&&c&&to>=0&&g_ownExit!=t&&to!=*(int*)(P(game,0x1e0)+0x14)){ g_ownExit=t; g_exitTo=to; g_lead=party::Self();
        u8 b[sizeof(Head)+10]; Head h=MakeHead(mLeave,game); memcpy(b,&h,sizeof h); b[sizeof h]=(u8)to; b[sizeof h+1]=(t[0x68]?1:0)|(*(int*)(P(game,0x1e0)+0x14)==1&&Bridge(game)?2:0); memcpy(b+sizeof h+2,t+0x6c,8); for(int i=0;i<c;i++) party::Send(f[i],b,sizeof b,true);
        if(to==8){ bool same=Award(game,9,true); if(!same&&g_owed){ int &k=*(int*)(B+0x3cb79d0); if(k>=0&&k<=24){ ((int*)(B+0x3cb7950))[k++]=9; same=true; } } g_owed=false; Log("[multi] the last light: in company %d, same companion %d",Award(game,7,true),same); }
        else { Log("[multi] leaving for %s, everybody comes along",n); party::Say(TOGETHER); g_fadesSent=0; SendFades(game); } }
    Fn<void>(0x15c350,t,game); }
static void LeaveIn(u8* game,u64 who,const u8* p){
    int to=p[0]; float when[2]; memcpy(when,p+2,8); if(!g_loaded||!g_playing||to>8||to==g_exitTo||(g_exitTo>=0&&g_lead<who)||to==*(int*)(P(game,0x1e0)+0x14)||!(when[0]>=0&&when[0]<30&&when[1]>=0&&when[1]<30)) return; // two doors at once: the lowest id decides
    if(to==8){ if(Award(game,9,false)) g_owed=true; Log("[multi] %llu walks into the last light, same companion all the way %d",who,g_owed); return; }
    GiveAtExit(game,*(int*)(P(game,0x1e0)+0x14),to,(p[1]&2)!=0);
    if(g_ownExit) g_ownExit[9]=0; g_ownExit=0; g_follow=true; g_followed=GetTickCount64(); g_exitTo=to; g_lead=who; memset(g_exit,0,sizeof g_exit); sprintf_s((char*)g_exit+0x48,16,"Level_%s",names[to]); *(u64*)(g_exit+0x58)=strlen((char*)g_exit+0x48); *(u64*)(g_exit+0x60)=15;
    float leave=(std::max)(when[1],2.5f); g_exit[9]=1; g_exit[0x68]=p[1]&1; *(float*)(g_exit+0x6c)=(std::min)((std::max)(when[0],.5f),leave-.5f); *(float*)(g_exit+0x70)=leave; Log("[multi] %llu leaves for %s, going along",who,names[to]); party::Say(TOGETHER); }
static void Follow(u8* game){ if(!g_follow) return; if(g_exit[9]) Fn<void>(0x15c350,g_exit,game); else if(GetTickCount64()-g_followed>60000) ForgetExit(); }
// The game remembers symbols and murals at once, but writes them to the disk only at a level's end, so leaving in the middle lost them. Here
// the save (the mod's own) is written soon after one was found. Save data = game+0x170: murals +0x30, symbols +0x5c in each level's 0x158 bytes; the scarf grows a little later.
static void KeepFound(u8* game){
    static u32 had[14]; static int scarf=-1; static bool known; static ULONGLONG found; ULONGLONG now=GetTickCount64(); if(!g_loaded||!g_playing||game[0x1c0330]){ known=false; if(found&&g_playing&&*(int*)(P(game,0x50)+0x200bc)==1){ Log("[save] leaving with a new find: saving"); Fn<void>(0xd7c00,game); } found=0; return; }
    u8* d=P(game,0x170); u32 has[14]; has[0]=*(u32*)(d+0x30); for(int i=0;i<13;i++) has[i+1]=*(u32*)(d+0x5c+i*0x158); int long_=*(int*)(P(game,0x1e0)+0x11c);
    if(known){ for(int i=0;i<14;i++) if(has[i]&~had[i]) found=now; if(long_>scarf&&scarf>=0) found=now; } known=true; memcpy(had,has,sizeof had); scarf=long_;
    if(found&&now-found>2500&&*(int*)(P(game,0x50)+0x200bc)==1){ found=0; Log("[save] a symbol or mural was found: saving"); Fn<void>(0xd7c00,game); } }
// The first level, when loaded, asks where the player comes from (EventFromXmb, 0x21bda0; menu +0xe8 and +0xec): the title when the game was just started, otherwise the list "Companions Met Along The Way".
// The same scene hands out the achievements kept for the end (7, 8, 9), which live in memory only: without it they are lost (0.8.5, the user, real Steam, 2026-12-31).
// The list belongs after the credits only: it came up when joining a friend, as if the journey were over (the user, real Steam, 2026-12-30). Without it one simply stands on the first dune.
static bool g_credits; static void FromTitle(u8* e){ u8* m=P(e,0x48); if(*(int*)(m+0xe8)!=1&&*(int*)(m+0xec)!=1&&!g_credits){ e[0xa]=0; u8 *day=P(e,0x50),*night=P(e,0x58);
        // The level is loaded as after the credits: night, dawn comes with the list. Daylight and scenery as at the title, without its menu and black screen; the opening films wait for "New Journey" and must not.
        int k=0; auto fire=[](u8* x){ (*(void(**)(u8*))(*(u8**)x+0x28))(x); }; bool known=day&&night&&*(u64*)(day+0x10)==9; if(known){ EachStep(day,0,[&](u8* x){ if(k==0||k==4||k==5||k==7||k==8) fire(x); k++; }); k=0; EachStep(night,0,[&](u8* x){ if(!k++) fire(x); }); }
        Log("[multi] first level, not after the credits: no list of companions, daylight %d",known); return; }
    if(g_credits) Log("[multi] first level after the credits"); g_credits=false; Fn<void>(0x21bda0,e); }
static void MenuUpdate(u8* menu,u8* game){
    static ULONGLONG calm,asked; static int to=-1; ULONGLONG now=GetTickCount64(); int level=*(int*)(P(game,0x1e0)+0x14);
    // "Continue" says the journey has begun while the menu's own level is still there, so a level counts only after two quiet seconds.
    static int was=-1; static u8 begun; if(g_loaded&&level!=was&&level>0) g_credits=level>=8; /* after the credits (8) come two more scenes, 10 and 11, before the first level */ if(!g_loaded||level!=was||begun!=menu[0x21]||game[0x1c0330]) calm=now; was=level; begun=menu[0x21]; // 0x1c0330: name of the level waiting to be loaded
    party::SetLevel(menu[0x21]&&now-calm>2000?level:-1); g_playing=menu[0x21]!=0; if(g_loaded) Follow(game); KeepFound(game); if(g_loaded) Met(game);
    if(g_loaded) Beside(game,now,now-calm); int want=party::PullTo(); if(want>=0&&now-calm>2000&&!(to==want&&now-asked<30000)){ // not while a level is loading, and once per target
        { to=want; asked=now; bool title=!menu[0x21]; char n[32]; sprintf_s(n,"Level_%s",names[want]); Log("[multi] going to %s%s",n,title?" from the title menu":""); party::Say("Joining session");
            // The friend has begun a new journey while we were in the title menu: begin it with them, with the opening film. This is what "New Journey" does (0x21aede), the level is loaded already.
            if(title&&want==0&&level==0&&party::HostAtOpening()){ Log("[multi] beginning the journey with the friend"); Fn<void>(0x21a710,game); menu[0x3c]=menu[0x21]=1; *(float*)(B+0x403e290)=-2; Fn<void>(0x21aa70,menu,game); return; }
            if(level<8) g_credits=false; if(title) Fn<void>(0xdaad0,game); menu[0x21]=1; *(float*)(B+0x403e290)=-2; Fn<void>(0xda6c0,game,(const char*)n,false,false); } }
    if(want<0) to=-1; Fn<void>(0x21aa70,menu,game); }
// Jerky movement at an honest 60 frames (the user, 2026-12-31): the game moves the world by "now minus the last frame" (0xf48db), and that wavers between 12 and 22 ms although the monitor shows the frames
// evenly. So the step is the mean of the last 32 frames, and what it lacks against the real time is made up little by little, at most a sixth of a frame at once: the clock of the world stays right.
// A real stop (three frames and more) is passed on as before, the game itself cuts it at 0.1 s. A test copy with JT_RAWSTEP keeps the game's way. tests/dt.py measures it.
static void EvenStep(void* o,float dt){
    static float last[32],sum,debt; static int n,at; static const bool raw=getenv("JT_RAWSTEP")!=0; float mean=n?sum/n:dt; if(raw){ Fn<void>(0xdad40,o,dt); return; }
    static int odd; if(n==32&&dt>3*mean){ if(++odd>4) n=at=0, debt=0; /* not a stop, the pace itself has changed: the first frames after the start take no time at all */ Fn<void>(0xdad40,o,dt); return; } odd=0;
    if(n<32) n++; last[at]=dt; at=(at+1)&31; sum=0; for(int i=0;i<n;i++) sum+=last[i]; mean=sum/n; if(n<32){ Fn<void>(0xdad40,o,dt); return; }
    debt+=dt-mean; float back=(std::max)(-mean/6,(std::min)(mean/6,debt*.1f)); debt-=back; Fn<void>(0xdad40,o,mean+back); }
// Unlocking an achievement, the game copies "<description> ==> new" into 128 bytes on the stack without looking at the length. The Russian text
// of number 9 has 177 bytes, and the game crashed when a new journey began. Cut it, not inside a letter.
static char* AwardText(const char* form,const char* what,const char* state){
    Log("[multi] achievement %d given",(int)((what-(char*)(B+0x3763f50))/0x198)); char* t=Fn<char*>(0x2e3090,form,what,state); if(t&&strlen(t)>127){ int n=127; while(n&&((u8)t[n]&0xC0)==0x80) n--; t[n]=0; Log("[multi] long achievement text cut"); } return t; }
bool multi::Install(){
    B=(u8*)GetModuleHandleA(0); if(!RaiseLimits()) return false; if(!GrowObjects()) return false; if(!DelayBanks()||!PatchGrid()) return false; RaiseCaps(); RaiseCloth(); RaiseLua(); RaiseVoices(); const u8 own[]={0x44,0x0F,0xB6,0x82,0xA2,0,0,0}; const u8 trig[]={0x48,0x83,0xEC,0x48,0x33,0xC0,0x48,0x89,0x44,0x24,0x20};
    return Redirect(0x2ba28a,0x2e3090,(void*)AwardText)&&Redirect(0xf4a9f,0xdad40,(void*)EvenStep)&&Redirect(0x1467e4,0x2b6fc0,(void*)Music)&&Redirect(0x148093,0x2b6fc0,(void*)Music)&&Redirect(0x161f9f,0x26eaa0,(void*)NameText)&&Virtual(0x219150,(void*)Meditate)&&Virtual(0x189b00,(void*)Trophy)&&Redirect(0xd6dbc,0xa2ec0,(void*)Init)&&Redirect(0xdc326,0xe45b0,(void*)Stones)&&Redirect(0x9f2b3,0x9d1e0,(void*)Figure)&&Virtual(0x166410,(void*)Zone)&&Virtual(0x15c350,(void*)LeaveLevel)&&Virtual(0x173590,(void*)StartSpot)&&PatchLift()&&Redirect(0x1599e0,0x158fb0,(void*)Carried)&&Redirect(0x1665b7,0x166710,(void*)ZoneFar)&&Redirect(0x1665da,0x166710,(void*)ZoneFar)&&Redirect(0x166601,0x166710,(void*)ZoneFar)&&Redirect(0x16f5f8,0xc2bd0,(void*)AltarStep)&&Redirect(0x15bf35,0xc2bd0,(void*)BranchStep)&&Redirect(0xd97b5,0xa32c0,(void*)Load)&&Redirect(0xd9fbc,0xa3fe0,(void*)Unload)&&
      Redirect(0xdb9e5,0x118030,(void*)Update)&&Redirect(0x23e45e,0x23f1a0,(void*)Pushed)&&Redirect(0x1183be,0xa54a0,(void*)UpdateLocal)&&Redirect(0xdbe8f,0x118690,(void*)UpdateData)&&Redirect(0xdbea2,0x117790,(void*)Render)&&Redirect(0xdbeae,0x118df0,(void*)Post)&&
      Redirect(0x10e329,0x10f0a0,(void*)AddShell)&&Redirect(0xdc8b4,0x10e360,(void*)Glow)&&Redirect(0xdd80c,0xde050,(void*)NetFrame)&&PatchVisible()&&Redirect(0x8a81e,0x273640,(void*)SetRobe)&&Redirect(0x8a84b,0x273640,(void*)SetRobe)&&Redirect(0x8a8c7,0x273640,(void*)SetRobe)&&Redirect(0x8a8ea,0x273640,(void*)SetRobe)&&Redirect(0x8a90d,0x273640,(void*)SetRobe)&&Redirect(0x8a933,0x273640,(void*)SetRobe)&&Virtual(0x217630,(void*)CapeInit)&&Virtual(0x2177c0,(void*)CapeUpdate)&&Redirect(0x24e4f8,0x13fbb0,(void*)SongOut)&&Redirect(0x13fba4,0x13fbb0,(void*)CryOut)&&Redirect(0x19f8d1,0x1a0090,(void*)Fish)&&Redirect(0x1a8203,0x10ba80,(void*)FishSay)&&Redirect(0x1a84a8,0x10ba80,(void*)FishSay)&&Redirect(0x1a87c8,0x10ba80,(void*)FishSay)&&Redirect(0x1a8a09,0x10ba80,(void*)FishSay)&&Redirect(0x1a8d74,0x10ba80,(void*)FishSay)&&Redirect(0x1a8f34,0x10ba80,(void*)FishSay)&&Redirect(0x1a90d2,0x10ba80,(void*)FishSay)&&Redirect(0x1403d9,0x13e6b0,(void*)SongUpdate)&&Virtual(0x165370,(void*)AsParty<0x165370>)&&Virtual(0x1882c0,(void*)AsParty<0x1882c0>)&&Virtual(0x18ac60,(void*)Wind)&&Virtual(0x172230,(void*)BothHere)&&Virtual(0x1569a0,(void*)Swim)&&
      Virtual(0x21bda0,(void*)FromTitle)&&Virtual(0x1739a0,(void*)WithMate<0x1739a0>)&&Virtual(0x173af0,(void*)WithMate<0x173af0>)&&Virtual(0x16b240,(void*)WithNearest<0x16b240>)&&
      Virtual(0x163a60,(void*)ForOthers<0x163a60>)&&Virtual(0x163740,(void*)ForOthers<0x163740>)&&Virtual(0x1647a0,(void*)Surf)&&Virtual(0x17d770,(void*)Settings)&&Redirect(0x14a94b,0x25c380,(void*)Strand)&&
      Virtual(0x2262b0,(void*)Cam<0x2262b0>)&&Virtual(0x2299d0,(void*)Cam<0x2299d0>)&&Virtual(0x22ed60,(void*)Cam<0x22ed60>)&&Virtual(0x167d30,(void*)ClothColour)&&Virtual(0x171100,(void*)Fade<0x171100>)&&Virtual(0x17cb40,(void*)Fade<0x17cb40>)&&Virtual(0x1b5920,(void*)Kiss<0x1b5920>)&&Virtual(0x1b5cd0,(void*)Kiss<0x1b5cd0>)&&Redirect(0x1b10c2,0x1b1110,(void*)Rider)&&Redirect(0x19b9a6,0x19be80,(void*)Boost)&&
      Redirect(0x1a68fe,0x19fc70,(void*)FishFriend)&&Redirect(0x1a0674,0x19fc70,(void*)FishFriend)&&Redirect(0x1a5c89,0x19fc70,(void*)FishFriend)&&Redirect(0x1a4d81,0x19fc70,(void*)FishFriend)&&Redirect(0x1a352e,0x19fc70,(void*)FishFriend)&&Redirect(0x1a11ab,0x19fc70,(void*)FishFriend)&&Redirect(0x1a6290,0x19fc70,(void*)FishFriend)&&Redirect(0x1a2696,0x19fc70,(void*)FishFriend)&&Redirect(0x1a1108,0x19fc70,(void*)FishFriend)&&Redirect(0x1a4f53,0x19fc70,(void*)FishFriend)&&
      Virtual(0x18cc70,(void*)TrailPlace)&&Virtual(0x177450,(void*)Disconnect)&&Virtual(0x170cd0,(void*)Hijack)&&Virtual(0x174510,(void*)TrailSize)&&Virtual(0x220420,(void*)Symbols)&&Redirect(0x13d08d,0x13ce20,(void*)Found)&&Redirect(0x13b3ab,0x13ce20,(void*)FoundByMate)&&Redirect(0xc4898,0xc48d0,(void*)FxPlace)&&
      Virtual(0x219630,(void*)EdgeGlow)&&Redirect(0x12931a,0x12a2b0,(void*)SandHit)&&Redirect(0x219d37,0x27fc80,(void*)GlowPicture)&&Virtual(0x217120,(void*)DustInit)&&Virtual(0x2171e0,(void*)DustUpdate)&&Virtual(0x17edd0,(void*)WaterGlow)&&Redirect(0x16f268,0x16ff10,(void*)Seat)&&Replace(0x9b5e0,own,8,Keeping((void*)OthersCreature))&&Redirect(0x1987d5,0x19aa90,(void*)PickTarget)&&Redirect(0x19b304,0x19aa90,(void*)PickTarget)&&Redirect(0x198b5c,0x9c370,(void*)AimMark)&&Redirect(0x1987c4,0x9c370,(void*)AimMark)&&
      Redirect(0x199247,0x19a560,(void*)AttackHit)&&Redirect(0x198f00,0x19a960,(void*)AttackPull)&&Virtual(0x1b0d00,(void*)RailStart)&&Virtual(0x1b0e60,(void*)RailUpdate)&&Virtual(0x1986f0,(void*)AttackStart)&&Virtual(0x198a90,(void*)AttackUpdate)&&Virtual(0x19b1d0,(void*)AttackChoice)&&Virtual(0x1bdd90,(void*)GuardUpdate)&&Redirect(0x246546,0x87ad0,(void*)BodyBalls)&&Redirect(0x17942f,0x179630,(void*)ClothSing)&&Redirect(0x16545a,0x165650,(void*)ClothTouch)&&Redirect(0x165c83,0x150880,(void*)AnyInside)&&Redirect(0xa98cb,0x273200,(void*)SetCenter)&&Redirect(0xa9a02,0x273200,(void*)SetCenter)&&Virtual(0x2152a0,(void*)LinkInit)&&Virtual(0x2155f0,(void*)LinkUpdate)&&Virtual(0x21aa70,(void*)MenuUpdate)&&Virtual(0x21d980,(void*)FarewellStart)&&Virtual(0x21d9c0,(void*)FarewellUpdate)&&Replace(0x155710,trig,sizeof trig,(void*)SendTrigger); }
void multi::WatchCrashes(){ B=(u8*)GetModuleHandleA(0); AddVectoredExceptionHandler(1,Crash); }
