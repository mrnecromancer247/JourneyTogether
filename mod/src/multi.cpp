// Players beyond the game's own pair. The game keeps one remote player inside PlayerBarn ("barn"), and its code finds that
// player by fixed offsets from the barn. Every extra player gets a shadow barn of the same layout whose remote half is a
// real Dude made by the game's constructor, so the game's own receive/smooth/update code works on it unchanged.
#include "local_steam.h"
#include "party.h"
#include "multi.h"
#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <vector>
#include <d3d11.h>
#include <d3d10.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static u8* B; static bool g_loaded; static int g_watch; // g_watch: frames left to check memory after somebody appeared (tests only)
#define POINT(w) do{ if(g_watch>0) multi::GuardPoint(w); }while(0)

static u8* g_game;
static const int BARN=0x28dd0, LOCAL=0xB0, REMOTE=0x146F0, N=3;
struct Slot { u8 *sh, *d; u64 who; u16 seq; bool have, shown; ULONGLONG last; }; static Slot g_s[N];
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

// ---- messages: the game's own bit stream and serializers, our own channel ------
struct Stream { int bit, pad; u8 *cur, *start; u32 size, write; int b2, p2; u8 *c2, *s2; u32 z2, w2; };
static Stream Open(u8* buf,u32 n,bool write){ Stream s={0,0,buf,buf,n,(u32)write,0,0,0,0,0,1}; return s; }
static u32 Used(const Stream& s){ return (u32)(s.cur-s.start)+(s.bit>0); }
enum { mState=1, mVars=2, mTrigger=3 };
#pragma pack(push,1)
struct Head { u8 type, epoch; u16 seq; int level; };
#pragma pack(pop)
static bool Linked(u8* barn,u64 who){ return who==party::GamePartner()&&party::GameConnected()&&(barn[0xa2]||barn[0xa4]); } // shown by the game itself
static Head MakeHead(u8 type,u8* game){ static u16 seq; Head h={type,P(game,0x260)[0x2010],seq++,*(int*)(P(game,0x1e0)+0x14)}; return h; }
static void ToExtras(u8* game,const void* d,u32 n){ u64 f[3]; int c=party::Friends(f); for(int i=0;i<c;i++) if(!Linked(P(game,0x1e0),f[i])) party::Send(f[i],d,n,true); }

// Shared world: numbered variables with a "changed here" mark. The game sends them to its one partner and clears the mark;
// we look just before that and pass the changes to everybody else.
struct Var { std::vector<u8> sent; bool changed, pending; }; static std::vector<Var> g_vars; static int g_varLevel=-1; static u8 g_varEpoch;
static u8* VarAt(u8* vb,u32 i){ return *(u8**)(vb+8+i*32); }
static bool VarIo(u8* v,Stream* s){ return ((bool(*)(void*,Stream*))(*(void***)v)[1])(v,s); }
static u32 VarBytes(u8* v,u8* out){ memset(out,0,256); Stream s=Open(out,256,true); VarIo(v,&s); return Used(s); }
static void SendVars(u8* game,u64 only,bool all){
    u8* vb=P(game,0x260); std::vector<u8> m(sizeof(Head)); Head h=MakeHead(mVars,game); memcpy(&m[0],&h,sizeof h);
    auto flush=[&]{ if(m.size()>sizeof h){ if(only) party::Send(only,&m[0],(u32)m.size(),true); else ToExtras(game,&m[0],(u32)m.size()); } m.resize(sizeof h); };
    for(u32 i=0;i<g_vars.size();i++){ Var& v=g_vars[i]; if(!(all?v.changed:v.pending)) continue; if(!all) v.pending=false; u8 b[256]; u32 n=VarBytes(VarAt(vb,i),b); if(n>250) continue;
        if(m.size()+n+3>1000) flush(); m.push_back((u8)i); m.push_back((u8)(i>>8)); m.push_back((u8)n); m.insert(m.end(),b,b+n); } flush(); }
static void ScanVars(u8* game){
    u8* vb=P(game,0x260); u32 n=*(u32*)(vb+0x2008); int lv=*(int*)(P(game,0x1e0)+0x14); if(n>256) return; u8 b[256];
    if(lv!=g_varLevel||vb[0x2010]!=g_varEpoch||n!=g_vars.size()){ g_varLevel=lv; g_varEpoch=vb[0x2010]; g_vars.assign(n,Var()); for(u32 i=0;i<n;i++){ u32 k=VarBytes(VarAt(vb,i),b); g_vars[i].sent.assign(b,b+k); } Log("[multi] level %d epoch %d: %u shared variables",lv,g_varEpoch,n); return; }
    for(u32 i=0;i<n;i++){ u8* v=VarAt(vb,i); if(!v[8]) continue; u32 k=VarBytes(v,b); Var& c=g_vars[i]; if(k==c.sent.size()&&!memcmp(b,c.sent.data(),k)) continue; c.sent.assign(b,b+k); c.changed=c.pending=true; }
    static ULONGLONG last; if(GetTickCount64()-last>=50){ last=GetTickCount64(); SendVars(game,0,false); } }
static void TakeVars(u8* game,const u8* p,const u8* e){
    u8* vb=P(game,0x260); while(p+3<=e){ u32 i=p[0]|p[1]<<8,n=p[2]; p+=3; if(p+n>e||i>=g_vars.size()) return; u8 b[256+16]={}; memcpy(b,p,n); p+=n;
        u8* v=VarAt(vb,i); u8 dirty=v[8]; Stream s=Open(b,256,false); VarIo(v,&s); v[8]=dirty; u8 now[256]; u32 k=VarBytes(v,now); g_vars[i].sent.assign(now,now+k); g_vars[i].changed=true; } }
static void SendTrigger(u8* trig,u8* game){ // replaces 0x155710: tell the others that a level event started here
    u8* m=P(game,0x180); if(m[0x11db4]){ u64 ev[3]={1,*(u16*)(trig+0x10),0}; Fn<bool>(0x10ba80,m+0x4870,(void*)ev); }
    if(!g_loaded) return; struct { Head h; u16 i; } t; t.h=MakeHead(mTrigger,game); t.i=*(u16*)(trig+0x10); ToExtras(game,&t,sizeof(Head)+2); }

static Slot* SlotOf(u64 who){ for(auto& s:g_s) if(s.who==who) return &s; return 0; }
static void AssignSlots(u8* barn){
    u64 f[3]; int n=party::Friends(f); auto want=[&](u64 w){ for(int i=0;i<n;i++) if(f[i]==w) return !Linked(barn,w); return false; };
    for(auto& s:g_s) if(s.who&&!want(s.who)){ Log("[multi] slot %d released",(int)(&s-g_s)); s.who=0; s.have=false; }
    for(int i=0;i<n;i++) if(want(f[i])&&!SlotOf(f[i])) if(Slot* s=SlotOf(0)){ s->who=f[i]; s->have=false; s->last=0; Log("[multi] slot %d for %llu",(int)(s-g_s),f[i]); } }
static void Receive(u8* game){
    u8* barn=P(game,0x1e0); u8 b[1200]; u64 from; u32 n;
    while(party::Read(&from,b,sizeof b,&n)){ if(n<sizeof(Head)) continue; Head h; memcpy(&h,b,sizeof h); u8* p=b+sizeof h; bool here=h.level==*(int*)(barn+0x14)&&h.epoch==P(game,0x260)[0x2010];
        if(h.type==mState){ Slot* s=SlotOf(from); if(!s||!s->sh||(s->have&&(short)(h.seq-s->seq)<=0)) continue; u8 t[1264]={}; memcpy(t,p,n-sizeof h); Stream st=Open(t,(u32)(n-sizeof h),false);
            Fn<bool>(0x117600,s->sh+0x60,&st); Fn<bool>(0xa1660,s->sh+0x28d30,&st); *(int*)(s->sh+0x64)=h.level; s->seq=h.seq; s->have=true; s->last=GetTickCount64(); *(float*)(s->sh+0x28dc4)=0; }
        else if(h.type==mVars){ if(here&&g_vars.size()&&g_varLevel==h.level) TakeVars(game,p,b+n); }
        else if(h.type==mTrigger&&here&&n>=sizeof h+2){ u32 i=*(u16*)p; u8* tb=P(game,0x258); if(i<*(u32*)(tb+0x4008)){ u8* t=*(u8**)(tb+8+i*8); Log("[multi] event %u from %llu",i,from); if(t) ((void(*)(void*))(*(void***)t)[15])(t); } } } }
static void NetFrame(u8* game){ g_game=game; // just before the game's own network frame
    u8* barn=P(game,0x1e0);
    // After a partner has gone the game keeps showing them for about ten seconds; take the ghost away at once.
    if(g_loaded&&party::Active()&&!party::GameConnected()&&(barn[0xa2]||barn[0xa4])){ static ULONGLONG told; if(GetTickCount64()-told>1000) Log("[multi] old partner removed"); told=GetTickCount64(); barn[0xa2]=barn[0xa4]=0; }
    if(g_loaded&&party::Active()){ AssignSlots(barn); ScanVars(game); Receive(game);
        static u32 k; u64 f[3]; int c=party::Friends(f); if(c&&(k++&1)==0){ u8 b[600]={}; Head h=MakeHead(mState,game); memcpy(b,&h,sizeof h); Stream s=Open(b+sizeof h,512,true);
            Fn<bool>(0x117600,barn+0x10,&s); Fn<bool>(0xa1660,barn+0xc0,&s); for(int i=0;i<c;i++) if(!Linked(barn,f[i])) party::Send(f[i],b,sizeof h+Used(s),false); } }
    else { for(auto& s:g_s) s.who=0; u64 from; u32 n; u8 b[1200]; while(party::Read(&from,b,sizeof b,&n)); }
    POINT("before net"); Fn<void>(0xde050,game); POINT("after net"); }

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
    g_loaded=true; Log("[multi] extra players loaded"); }
static void Unload(void* d,void* m){ Fn<void>(0xa3fe0,d,m); g_loaded=false; g_vars.clear(); g_varLevel=-1; for(auto& s:g_s) if(s.d) Fn<void>(0xa3fe0,(void*)s.d,m); Log("[multi] extra players unloaded"); }
// What the level start-up object (0x173590) does for the built-in remote: outfit, skeleton, scale, "ready" flag.
static void Dress(u8* d,u8* like,u8* game){
    *(u32*)(d+0x1430)=*(u32*)(like+0x1430); u8* o=P(like,0x2238); if(!o||!like[0x1479]||(P(d,0x2238)==o&&d[0x1479])) return;
    u8* a=P(o,0xa0); u8* n=a?P(a,0x10):0; if(!n) return; n+=8; const char* name=*(u64*)(n+0x18)>=0x10?*(const char**)n:(const char*)n;
    *(u8**)(d+0x2238)=o; Fn<void>(0x263190,(void*)(d+0x160),*(void**)(game+0x28),name); d[0x1479]=1; Log("[multi] dressed as %s",name); }
static float Dist2(u8* a,u8* b){ float r=0; for(int k=0;k<3;k++){ float x=((float*)(a+0x10))[k]-((float*)(b+0x10))[k]; r+=x*x; } return r; }
static void UpdateLocal(u8* me,u8* game,void* dir,void* cam,u8* other,u8 f){ // "other" is who charges the scarf by touch: take the nearest
    for(auto& s:g_s) if(s.shown&&(!other||Dist2(me,s.d)<Dist2(me,other))) other=s.d; Fn<void>(0xa54a0,(void*)me,(void*)game,dir,cam,(void*)other,f); }
static void Update(u8* barn,u8* game){
    if(g_watch>0) g_watch--; POINT("before barn update"); MoveShells(P(game,0xf0)); Fn<void>(0x118030,barn,game); POINT("after barn update"); if(!g_loaded) return; u8* time=P(game,0x68); u8* q=P(game,0x178); u8* me=barn+LOCAL;
    for(auto& s:g_s){ int i=(int)(&s-g_s); u8 *sh=s.sh,*d=s.d; Dress(d,barn+REMOTE,game);
        bool on=s.who&&s.have&&GetTickCount64()-s.last<5000&&*(int*)(sh+0x64)==*(int*)(barn+0x14)&&d[0x1479];
        if(on&&!s.shown){ g_watch=45; POINT("before reset"); Fn<void>(0xa45d0,(void*)d); sh[0xa1]=1; sh[0xa2]=1; int own=*(int*)(me+0x74); *(int*)(d+0x74)=(own+1+i*6+(int)(s.who%6))%20; SendVars(game,s.who,true); Log("[multi] slot %d appears at %.1f %.1f %.1f",i,*(float*)(sh+0x28d30),*(float*)(sh+0x28d34),*(float*)(sh+0x28d38)); }
        if(!on){ if(s.shown) Log("[multi] slot %d disappears",i); s.shown=false; sh[0xa2]=0; Fn<void>(0xa40e0,(void*)d,(void*)P(game,0x150));
            Fn<void>(0x87880,(void*)(d+0x9b38)); continue; } // the robe and scarf are separate cloth: without this they stay hanging in the air
        s.shown=true; float& age=*(float*)(sh+0x28dc4); age+=*(float*)(time+0xc); Fn<void>(0x118730,sh,game);
        __declspec(align(16)) float dir[4]; float k=Fn<float>(0x117fd0,age); for(int j=0;j<4;j++) dir[j]=((float*)(sh+0x80))[j]*k;
        Fn<void>(0xa54a0,(void*)d,(void*)game,(void*)dir,(void*)(sh+0x90),(void*)me,(u8)(!q[0x4e]&&!q[0x4d])); POINT("after extra update"); } }
static void UpdateData(u8* barn,u8* game){ POINT("before data"); Fn<void>(0x118690,barn,game); POINT("after own data"); if(!g_loaded) return;
    for(auto& s:g_s) if(s.shown){ u8* real=P(game,0x1a8); memcpy(g_push,real,0x10); *(u32*)(g_push+0xf10)=0; *(u8**)(game+0x1a8)=g_push; Fn<void>(0xa6350,(void*)s.d,(void*)game,(void*)(s.sh+0x90),(u8)1); *(u8**)(game+0x1a8)=real; MergePush(real); POINT("after extra data"); } }
static void WearBody(u8* game,u8* d);
static void Render(u8* barn,u8* ctx){
    POINT("before render"); if(g_loaded&&g_game&&(barn[0xa2]||barn[0xa4])&&barn[REMOTE+0x1479]) WearBody(g_game,barn+REMOTE); Fn<void>(0x117790,barn,ctx); POINT("after own render"); if(!g_loaded) return;
    for(auto& s:g_s) if(s.shown){ u8* d=s.d; // the remote half of 0x117790
        if(g_game) WearBody(g_game,d);
        Fn<void>(0x274d70,(void*)(d+0x830)); Fn<void>(0x274d70,(void*)(d+0xed0));
        Fn<void>(0x274d70,(void*)(d+0x1e0)); Fn<void>(0x263aa0,(void*)(d+0x160),*(void**)(ctx+0x18));
        if(d[0xd40]) Fn<void>(0x263aa0,(void*)(d+0x7b0),*(void**)(ctx+0x60)); if(d[0x13e0]) Fn<void>(0x263aa0,(void*)(d+0xe50),*(void**)(ctx+0x60)); } }
static void Post(u8* barn){ POINT("after extra render"); Fn<void>(0x118df0,barn); POINT("after own post"); if(g_loaded) for(auto& s:g_s) if(s.shown) Fn<void>(0xa9d20,(void*)s.d); }

// Outfits. Robes of all other players are drawn in one go with one set of textures, so everybody would wear the same robe.
// The robe shader (Cloth_fs) reads the mask at 4u, and the colours at 2u plus 0 or 1/2: the two halves are the plain and the other
// version of the robe. Our own textures are four times as wide and have room for four players (0..2 extra players, 3 the game's own
// partner); u of a robe becomes u/4 + player/16. So the mask holds four whole masks side by side, a colour texture holds four left
// halves and then four right halves, and the fabric pattern, which uses the same coordinates, is simply repeated four times.
struct Sheet { ID3D11Texture2D* tex; ID3D11ShaderResourceView* view; u8 obj[0x120], in[0xC0]; }; static Sheet g_sheet[4]; // colours, glow, mask, fabric
struct Ref { void* vt; void *p,*a,*b; u64 f; }; static Ref g_body[4]; // Ninja, NinjaWhite and their glow
static int g_worn[4]={-1,-1,-1,-1}, g_again[4]; static bool g_sheetsOk;
static u32 Tier(u8* d){ u32 t=*(u32*)(d+0x70); return t>6?6:t; }
static u8* TexOf(void* handle){ u8* r=handle?P((u8*)handle,0x10):0; return r?P(r,0xc8):0; }
static ID3D11Texture2D* D3D(u8* obj){ u8* in=obj?P(obj,0x70):0; return in?*(ID3D11Texture2D**)(in+0x38):0; }
static bool CopyPart(int k,int q,u8* obj){ // put the textures of one player into our sheet; k==3: repeat the fabric
    ID3D11Texture2D* src=D3D(obj); if(!src) return false; D3D11_TEXTURE2D_DESC sd; src->GetDesc(&sd); Sheet& s=g_sheet[k]; if(k==3&&s.tex) return true;
    ID3D11Device* dev=0; src->GetDevice(&dev); ID3D11DeviceContext* c=0; dev->GetImmediateContext(&c); bool ok=true; u32 cw=sd.Width;
    if(!s.tex){ ID3D10Multithread* m=0; if(SUCCEEDED(c->QueryInterface(__uuidof(ID3D10Multithread),(void**)&m))){ m->SetMultithreadProtected(TRUE); m->Release(); }
        D3D11_TEXTURE2D_DESC d=sd; d.Width=sd.Width*4; d.Usage=D3D11_USAGE_DEFAULT; d.CPUAccessFlags=0; d.BindFlags=D3D11_BIND_SHADER_RESOURCE; d.MipLevels=1; while(d.MipLevels<sd.MipLevels&&(cw>>d.MipLevels)>1) d.MipLevels++;
        D3D11_SHADER_RESOURCE_VIEW_DESC v; (*(ID3D11ShaderResourceView**)(P(obj,0x70)+0x40))->GetDesc(&v); v.Texture2D.MostDetailedMip=0; v.Texture2D.MipLevels=d.MipLevels;
        ok=SUCCEEDED(dev->CreateTexture2D(&d,0,&s.tex))&&SUCCEEDED(dev->CreateShaderResourceView(s.tex,&v,&s.view));
        if(ok){ memcpy(s.obj,obj,sizeof s.obj); memcpy(s.in,P(obj,0x70),sizeof s.in); *(void**)(s.in+0x38)=s.tex; *(void**)(s.in+0x40)=s.view; *(void**)(s.obj+0x70)=s.in; }
        Log("[multi] outfit sheet %d: %ux%u, %u levels, format %u, %s",k,d.Width,d.Height,d.MipLevels,(u32)d.Format,ok?"made":"failed"); }
    D3D11_TEXTURE2D_DESC td; if(ok){ s.tex->GetDesc(&td); ok=td.Width==sd.Width*4&&td.Height==sd.Height&&td.Format==sd.Format; if(!ok) Log("[multi] outfit texture of another size: %ux%u",sd.Width,sd.Height); }
    if(ok) for(u32 m=0;m<td.MipLevels;m++){ u32 h=sd.Height>>m; if(!h) h=1; u32 parts=k<2?2:1, w=(cw>>m)/parts; if(!w) break;
        for(u32 i=0;i<4;i++) if(k==3||i==(u32)q) for(u32 p=0;p<parts;p++){ D3D11_BOX b={p*w,0,0,p*w+w,h,1}; c->CopySubresourceRegion(s.tex,m,(p*4+i)*w,0,0,src,m,&b); } }
    c->Release(); dev->Release(); return ok; }
static void MoveRobe(u8* cloth,u8* d,int q){ // texture coordinates of the robe: cloth barn +0x378080, one pair per point; u runs down the robe, 0..1/4
    u8* g=P(d,0x9b40); if(!g) return; int n=*(int*)(g+0x91b0); if(n>8) n=8;
    for(int j=0;j<n;j++){ u8* p=P(g,j*32); p=p?P(p,0x10):0; p=p?P(p,0x18):0; if(!p||*(int*)(p+0xc94)!=4) continue; u64 i=(p-cloth-0x80)/0xd00; if(i>=0x300) continue;
        u8* r=cloth+0x270080+i*0xe0; u32 at=*(u32*)(r+0x44),num=*(u32*)(r+0x54); if(!num||at+num>24576) continue; float* uv=(float*)(cloth+0x378080)+at*2; float a=9,b=-9; for(u32 k=0;k<num;k++){ float u=uv[k*2]; if(u<a) a=u; if(u>b) b=u; }
        if(b-a>0.1f){ for(u32 k=0;k<num;k++) uv[k*2]=uv[k*2]*0.25f+q/16.f; } // as the game made it
        else { int now=(int)((a+b)*8); if(now!=q) for(u32 k=0;k<num;k++) uv[k*2]+=(q-now)/16.f; } } }
static void Wear(u8* game,u8* d,int q){ // every frame for every other player in sight
    u8* cloth=P(game,0x108); void* res=P(game,0x28); u32 t=Tier(d); if(g_worn[q]!=(int)t){ g_again[q]=3; }
    if(g_again[q]>0&&(g_worn[q]!=(int)t||*(u32*)(B+0x3c94294)%60==(u32)q)){ // copied a few times over: the texture may still be loading
        Fn<void>(0x8ab10,(void*)cloth,4,res,((char**)(B+0x5c41f0))[t],((char**)(B+0x5c4230))[t],((char**)(B+0x5c4268))[t]); bool ok=true;
        for(int k=0;k<3;k++) ok=CopyPart(k,q,TexOf(P(cloth,0x666d70+4*0x630+k*0x28)))&&ok; ok=CopyPart(3,0,TexOf(P(cloth,0x6698c0)))&&ok;
        if(g_worn[q]!=(int)t) Log("[multi] player %d wears outfit %u",q,t); g_worn[q]=(int)t; g_again[q]--; g_sheetsOk=ok; }
    if(g_sheetsOk) MoveRobe(cloth,d,q); }
static void SetRobe(u8* inst,const char* name,void* tex){ // the game gives the drawing element its textures
    u8* k=g_game?P(g_game,0x108):0; u8* robe=k?k+0x666ee8+4*0x630:0;
    if(inst==robe&&g_sheetsOk) { static const char* names[4]={"textureAtlasA","textureAtlasB","textureMask","textureDetail"}; for(int i=0;i<4;i++) if(!strcmp(name,names[i])) tex=g_sheet[i].obj; } Fn<void>(0x273640,inst,name,tex); }
static void WearBody(u8* game,u8* d){ // body and hood: red or white
    static const char* names[4]={"Ninja","NinjaWhite","NinjaGlow","NinjaWhiteGlow"}; void* res=P(game,0x28);
    for(int i=0;i<4;i++) if(!g_body[i].vt){ g_body[i].vt=B+0x5cd680; Fn<void>(0x8ee60,res,names[i],(void*)&g_body[i]); }
    int w=Tier(d)>3; u8 *a=TexOf(g_body[w].p),*b=TexOf(g_body[2+w].p); if(a) Fn<void>(0x273640,(void*)(d+0x1e0),"textureAtlasA",(void*)a); if(b) Fn<void>(0x273640,(void*)(d+0x1e0),"textureAtlasB",(void*)b); }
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
static void CapeUpdate(u8* r,u8* game){
    POINT("before cape"); Fn<void>(0x2177c0,r,game); POINT("after own cape"); if(!g_loaded) return; u8* barn=P(game,0x1e0); u8* own=barn+REMOTE; float dt=*(float*)(P(game,0x68)+0x10);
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
        Fn<void>(0x24c010,(void*)d,dt,(void*)&c,(void*)0,(void*)0,(void*)P(game,0x150)); POINT("after extra cape"); } }
// Cloth outside the picture is skipped. With one remote player that never mattered, but when one of several remote robes is
// skipped the others are drawn with wrong data (sand coloured). So robes and scarves of the others (elements 4, 5) always count as visible.
// The caller keeps values in registers a normal function may change, so this is a hand-made stub: element number is at [r14].
static bool PatchVisible(){
    const u8 code[]={0x41,0x8B,0x06, 0x83,0xE0,0xFE, 0x83,0xF8,0x04, 0x75,0x03, 0xB0,0x01, 0xC3}; // if((*r14&~1)==4) return true; else go on to the original
    if(!Near()) return false; u8* t=g_near+2048; memcpy(t,code,sizeof code); Jump(t+sizeof code,B+0x85bd0);
    u8* s=B+0x8a171; if(s[0]!=0xE8||s+5+*(int*)(s+1)!=B+0x85bd0){ Log("[multi] unexpected code at 8a171"); return false; }
    DWORD o; VirtualProtect(s,5,PAGE_EXECUTE_READWRITE,&o); *(int*)(s+1)=(int)(t-(s+5)); VirtualProtect(s,5,o,&o); FlushInstructionCache(GetCurrentProcess(),s,5); return true; }
static bool Virtual(u32 rva,void* hook){ // replace a virtual function in the class tables
    auto nt=(IMAGE_NT_HEADERS*)(B+((IMAGE_DOS_HEADER*)B)->e_lfanew); auto sec=IMAGE_FIRST_SECTION(nt); int n=0;
    for(int i=0;i<nt->FileHeader.NumberOfSections;i++) if(!memcmp(sec[i].Name,".rdata",6)) for(u64 *q=(u64*)(B+sec[i].VirtualAddress),*e=(u64*)((u8*)q+(sec[i].Misc.VirtualSize&~7));q<e;q++) if(*q==(u64)(B+rva)){
        DWORD o; VirtualProtect(q,8,PAGE_READWRITE,&o); *q=(u64)hook; VirtualProtect(q,8,o,&o); n++; }
    if(n!=1) Log("[multi] virtual %x found %d times",rva,n); return n>0; }

static LONG CALLBACK Crash(EXCEPTION_POINTERS* e){ // tests only: name the place of a crash and save a dump before the process dies
    auto r=e->ExceptionRecord; if(r->ExceptionCode!=0xC0000005&&r->ExceptionCode!=0xC0000374&&r->ExceptionCode!=0x80000003) return EXCEPTION_CONTINUE_SEARCH; static LONG n; if(InterlockedIncrement(&n)>1) return EXCEPTION_CONTINUE_SEARCH;
    HMODULE m=0; char f[MAX_PATH]=""; GetModuleHandleExA(6,(LPCSTR)r->ExceptionAddress,&m); GetModuleFileNameA(m,f,sizeof f); char* s=strrchr(f,'\\');
    Log("[crash] at %s+%llx %s %llx, thread %u",s?s+1:"?",(u64)r->ExceptionAddress-(u64)m,r->ExceptionInformation[0]?"writing":"reading",(u64)r->ExceptionInformation[1],GetCurrentThreadId());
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
bool multi::Install(){
    B=(u8*)GetModuleHandleA(0); if(!RaiseLimits()) return false; RaiseCaps(); RaiseCloth(); RaiseLua(); const u8 trig[]={0x48,0x83,0xEC,0x48,0x33,0xC0,0x48,0x89,0x44,0x24,0x20};
    return Redirect(0xd6dbc,0xa2ec0,(void*)Init)&&Redirect(0xd97b5,0xa32c0,(void*)Load)&&Redirect(0xd9fbc,0xa3fe0,(void*)Unload)&&
      Redirect(0xdb9e5,0x118030,(void*)Update)&&Redirect(0x1183be,0xa54a0,(void*)UpdateLocal)&&Redirect(0xdbe8f,0x118690,(void*)UpdateData)&&Redirect(0xdbea2,0x117790,(void*)Render)&&Redirect(0xdbeae,0x118df0,(void*)Post)&&
      Redirect(0x10e329,0x10f0a0,(void*)AddShell)&&Redirect(0xdc8b4,0x10e360,(void*)Glow)&&Redirect(0xdd80c,0xde050,(void*)NetFrame)&&PatchVisible()&&Redirect(0x8a8c7,0x273640,(void*)SetRobe)&&Redirect(0x8a8ea,0x273640,(void*)SetRobe)&&Redirect(0x8a90d,0x273640,(void*)SetRobe)&&Redirect(0x8a933,0x273640,(void*)SetRobe)&&Virtual(0x217630,(void*)CapeInit)&&Virtual(0x2177c0,(void*)CapeUpdate)&&Replace(0x155710,trig,sizeof trig,(void*)SendTrigger); }
void multi::WatchCrashes(){ B=(u8*)GetModuleHandleA(0); AddVectoredExceptionHandler(1,Crash); }
