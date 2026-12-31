#include "local_steam.h"
#include "party.h"
#include "menu.h"
#include <d3d11.h>
#include <xinput.h>
#include <string>
#include <vector>
#include <deque>
#include <algorithm>
#include "../build/menu_vs.h"
#include "../build/menu_ps.h"
typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8; typedef std::wstring Str;

// ---- all texts ---------------------------------------------------------------
static const wchar_t *T_TITLE=L"JOURNEY TOGETHER", *T_INVITE=L"Invite friend", *T_LEAVE=L"Leave party", *T_CLOSE=L"Close", *T_PARTY=L"Party",
 *T_YOU=L"you", *T_NOPARTY=L"You are travelling alone", *T_WAIT=L"Waiting for a friend\x2026", *T_BUSY=L"Connecting\x2026",
 *T_LINKING=L"connecting\x2026", *T_LINKED=L"connected", *T_LOST=L"no answer", *T_FULL=L"Party is full", *T_KEYS=L"F1  or  L3 + R3   close",
 *T_COLOUR=L"Robe", *T_COLOURS[party::COLOURS]={L"Red",L"Turquoise",L"Green",L"Plum"};

// ---- shared between the game's main thread and the thread that shows frames ----
enum Key { kUp, kDown, kOk, kLeft, kRight };
struct Lock { static CRITICAL_SECTION c; Lock(){ EnterCriticalSection(&c); } ~Lock(){ LeaveCriticalSection(&c); } }; CRITICAL_SECTION Lock::c;
static bool g_on; static volatile bool g_open; static std::deque<Key> g_keys;
struct Item { Str text; bool on; int id; int colour=-1; }; struct Row { Str name, state; int tone; int colour=0; };
struct Model { bool open=false; int sel=0, count=0; std::vector<Item> items; std::vector<Row> rows; Str head, notice; bool operator==(const Model& o) const {
    if(open!=o.open||sel!=o.sel||count!=o.count||head!=o.head||notice!=o.notice||items.size()!=o.items.size()||rows.size()!=o.rows.size()) return false;
    for(size_t i=0;i<items.size();i++) if(items[i].text!=o.items[i].text||items[i].on!=o.items[i].on||items[i].colour!=o.items[i].colour) return false;
    for(size_t i=0;i<rows.size();i++) if(rows[i].name!=o.rows[i].name||rows[i].state!=o.rows[i].state||rows[i].colour!=o.rows[i].colour) return false; return true; } };
static Model g_model;                                  // guarded by Lock
static void Toggle(){ Lock l; g_open=!g_open; g_keys.clear(); Log("[menu] %s",g_open?"open":"closed"); }
static void Press(Key k){ Lock l; if(g_open) g_keys.push_back(k); }

// ---- input: the menu sees it first, and while it is open the game sees nothing --
static BOOL (WINAPI *rPeek)(LPMSG,HWND,UINT,UINT,UINT); static UINT (WINAPI *rRaw)(HRAWINPUT,UINT,LPVOID,PUINT,UINT);
static SHORT (WINAPI *rAsync)(int); static BOOL (WINAPI *rCursor)(LPPOINT); static DWORD (WINAPI *rXInput)(DWORD,XINPUT_STATE*); static int (*rSce)(int,u8*);
static BOOL WINAPI hPeek(LPMSG m,HWND w,UINT a,UINT b,UINT f){
    BOOL r=rPeek(m,w,a,b,f); if(!r||!(f&PM_REMOVE)) return r; bool was=g_open;
    if(m->message==WM_KEYDOWN){ bool again=(m->lParam&0x40000000)!=0;
        switch(m->wParam){ case VK_F1: if(!again) Toggle(); m->message=WM_NULL; return r; case VK_ESCAPE: if(was&&!again) Toggle(); break;
        case VK_UP: case 'W': Press(kUp); break; case VK_DOWN: case 'S': Press(kDown); break; case VK_LEFT: case 'A': Press(kLeft); break; case VK_RIGHT: case 'D': Press(kRight); break; case VK_RETURN: case VK_SPACE: if(!again) Press(kOk); break; } }
    if(was&&(m->message==WM_KEYDOWN||m->message==WM_CHAR||m->message==WM_LBUTTONDOWN||m->message==WM_RBUTTONDOWN||m->message==WM_MBUTTONDOWN||m->message==WM_MOUSEWHEEL)) m->message=WM_NULL;
    return r; }
static UINT WINAPI hRaw(HRAWINPUT h,UINT c,LPVOID d,PUINT n,UINT hs){ // releases still pass, so no key stays stuck
    UINT r=rRaw(h,c,d,n,hs); if(g_open&&d&&c==RID_INPUT&&r!=(UINT)-1&&r>=sizeof(RAWINPUTHEADER)+sizeof(RAWKEYBOARD)){ auto i=(RAWINPUT*)d;
        if(i->header.dwType==RIM_TYPEKEYBOARD&&(i->data.keyboard.Message==WM_KEYDOWN||i->data.keyboard.Message==WM_SYSKEYDOWN)) i->data.keyboard.Message=0; }
    return r; }
static SHORT WINAPI hAsync(int k){ return g_open?0:rAsync(k); }
static BOOL WINAPI hCursor(LPPOINT p){ return g_open?FALSE:rCursor(p); } // the game then skips its mouse handling
enum { pUp=1, pDown=2, pOk=4, pBack=8, pMenu=16, pLeft=32, pRight=64 };
static void PadKeys(int now,int& was){ int hit=now&~was; was=now; if(hit&pMenu){ Toggle(); return; } if(!g_open) return; if(hit&pUp) Press(kUp); if(hit&pDown) Press(kDown); if(hit&pLeft) Press(kLeft); if(hit&pRight) Press(kRight); if(hit&pOk) Press(kOk); if(hit&pBack) Toggle(); }
static DWORD WINAPI hXInput(DWORD u,XINPUT_STATE* s){
    DWORD r=rXInput(u,s); if(r||u>3) return r; static int was[4]; static WORD held[4]; static XINPUT_GAMEPAD last[4]; static DWORD packet[4];
    XINPUT_GAMEPAD& g=s->Gamepad; WORD b=g.wButtons; const WORD both=XINPUT_GAMEPAD_LEFT_THUMB|XINPUT_GAMEPAD_RIGHT_THUMB; bool open=g_open;
    PadKeys(((b&XINPUT_GAMEPAD_DPAD_UP)||g.sThumbLY>18000?pUp:0)|((b&XINPUT_GAMEPAD_DPAD_DOWN)||g.sThumbLY<-18000?pDown:0)|((b&XINPUT_GAMEPAD_DPAD_LEFT)||g.sThumbLX<-22000?pLeft:0)|((b&XINPUT_GAMEPAD_DPAD_RIGHT)||g.sThumbLX>22000?pRight:0)|(b&XINPUT_GAMEPAD_A?pOk:0)|(b&XINPUT_GAMEPAD_B?pBack:0)|((b&both)==both?pMenu:0),was[u]);
    if(open||g_open){ held[u]=b; memset(&g,0,sizeof g); } else { held[u]&=b; g.wButtons=b&~held[u]; } // a button that closed the menu counts only after its release
    if(memcmp(&g,&last[u],sizeof g)){ last[u]=g; packet[u]++; } s->dwPacketNumber=packet[u]; return r; }
static int hSce(int h,u8* d){ // PlayStation pad: buttons, sticks 0..255, triggers; connected flag at 0x4c
    int r=rSce(h,d); if(r||!d[0x4c]) return r; static int was; static u32 held; u32& b=*(u32*)d; u32 in=b; bool open=g_open;
    PadKeys((in&0x10||d[5]<50?pUp:0)|(in&0x40||d[5]>205?pDown:0)|(in&0x80||d[4]<40?pLeft:0)|(in&0x20||d[4]>215?pRight:0)|(in&0x4000?pOk:0)|(in&0x2000?pBack:0)|((in&6)==6?pMenu:0),was);
    if(open||g_open){ held=in; b=0; d[4]=d[5]=d[6]=d[7]=128; d[8]=d[9]=0; } else { held&=in; b=in&~held; } return r; }

// ---- contents ------------------------------------------------------------------
static Str Wide(const char* s){ if(!s) return L""; int n=MultiByteToWideChar(CP_UTF8,0,s,-1,0,0); Str w(n>0?n:1,0); MultiByteToWideChar(CP_UTF8,0,s,-1,&w[0],n); w.resize(wcslen(w.c_str())); return w; }
void menu::Update(const char* (*nameOf)(u64)){
    if(!g_on) return; static int sel; static Str notice; static ULONGLONG until; ULONGLONG now=GetTickCount64();
    std::string say; u64 who; while(party::TakeNotice(&say,&who)){ notice=who?Wide(nameOf(who))+L" "+Wide(say.c_str()):Wide(say.c_str()); until=now+6000; }
    if(now>until) notice.clear();
    party::Member m[3]; int n=party::Members(m); bool in=party::Active(), busy=party::Joining();
    Model v; v.items={ {T_INVITE,party::Ready()&&!busy&&n<party::Limit()-1,0}, {T_LEAVE,in,1}, {T_CLOSE,true,2} }; int mine=in?party::Colour(party::Self()):party::Wish(); if(party::Limit()>2) v.items.insert(v.items.begin()+2,Item{Str(T_COLOUR)+L":  "+T_COLOURS[mine],true,3,mine}); if(n>=party::Limit()-1) v.items[0].text=T_FULL;
    std::deque<Key> keys; { Lock l; keys.swap(g_keys); }
    int c=(int)v.items.size(), act=-1; auto step=[&](int d){ do sel=(sel+d+c)%c; while(!v.items[sel].on); };
    static bool was; if(g_open&&!was) sel=0; was=g_open; if(!v.items[sel].on) step(1);
    for(Key k:keys){ if(k==kUp) step(-1); else if(k==kDown) step(1); else if(k==kOk&&v.items[sel].id!=3) act=v.items[sel].id; else if(v.items[sel].id==3){ // the next colour nobody wears; red is always free
        int to=mine; do to=(to+(k==kLeft?party::COLOURS-1:1))%party::COLOURS; while(!party::Free(to)); party::Choose(to); mine=to; v.items[sel].colour=to; v.items[sel].text=Str(T_COLOUR)+L":  "+T_COLOURS[to]; } }
    v.open=g_open; v.sel=sel; v.notice=notice; v.count=in?n+1:0; v.head=busy?T_BUSY:!in?T_NOPARTY:n?L"":T_WAIT;
    if(in){ v.rows.push_back({Wide(nameOf(party::Self())),T_YOU,0,party::Colour(party::Self())}); for(int i=0;i<n;i++) v.rows.push_back({Wide(nameOf(m[i].id)),m[i].state==0?T_LINKING:m[i].state==1?T_LINKED:T_LOST,m[i].state,party::Colour(m[i].id)}); }
    { Lock l; g_model=v; }
    if(act==0) party::Invite(); else if(act==1) party::Leave(); else if(act==2) Toggle(); }

// ---- drawing the picture (GDI, so names in any alphabet find a font) -------------
struct Canvas { int w=0,h=0; std::vector<u32> px; void Size(int W,int H){ w=W; h=H; px.assign((size_t)W*H,0); }
    void Dot(int x,int y,u32 rgb,float a){ if(x<0||y<0||x>=w||y>=h||a<=0) return; if(a>1) a=1; u32& d=px[(size_t)y*w+x]; u32 o=0;
        for(int s=0;s<32;s+=8){ float c=s==24?255.f:(float)(rgb>>s&255), v=c*a+(float)(d>>s&255)*(1-a); o|=(u32)(v+.5f)<<s; } d=o; } };
static const u32 GOLD=0xE9C98A, PALE=0xF6E9CF, DIM=0x94836A, RED=0xE08A6A;
static const u32 ROBE[party::COLOURS]={0xB8472A,0x2FA3AE,0x2F8F5B,0x9A4A8C}; // as the robes look in the sun
static float Sm(float a){ a=a<0?0:a>1?1:a; return a*a*(3-2*a); }
struct Painter { Canvas& c; float s; HDC dc=CreateCompatibleDC(0); explicit Painter(Canvas& k,float S):c(k),s(S){} ~Painter(){ DeleteDC(dc); }
    const wchar_t* face=L"Palatino Linotype"; static const int Q=4; // text is drawn four times larger and averaged down: true letter shapes at any size
    HFONT Font(float size,bool italic){ return CreateFontW(-(int)(size*s*Q+.5f),0,0,0,FW_NORMAL,italic,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,VARIABLE_PITCH|FF_ROMAN,face); }
    int Width(const Str& t,float size){ HFONT f=Font(size,false); auto o=SelectObject(dc,f); SIZE z={}; GetTextExtentPoint32W(dc,t.c_str(),(int)t.size(),&z); SelectObject(dc,o); DeleteObject(f); return z.cx/Q; }
    void Text(const Str& t,float x,float y,float w,float size,u32 rgb,float a,UINT align=DT_LEFT,bool italic=false,float space=0){
        int W=(int)(w*s),H=(int)(size*1.5f*s),X=(int)(x*s),Y=(int)(y*s); if(t.empty()||W<=0||H<=0) return;
        BITMAPINFO bi={}; bi.bmiHeader={sizeof(BITMAPINFOHEADER),W*Q,-H*Q,1,32,BI_RGB}; u32* bits=0; HBITMAP bm=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,0,0); if(!bm) return;
        auto ob=SelectObject(dc,bm); HFONT f=Font(size,italic); auto of=SelectObject(dc,f); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,0xffffff);
        RECT r={0,0,W*Q,H*Q};
        if(space>0){ int e=(int)(space*s*Q); SetTextCharacterExtra(dc,e); SIZE z={}; GetTextExtentPoint32W(dc,t.c_str(),(int)t.size(),&z); TextOutW(dc,(W*Q-z.cx+e)/2,(H*Q-z.cy)/2,t.c_str(),(int)t.size()); SetTextCharacterExtra(dc,0); } // spaced titles are centred by hand
        else DrawTextW(dc,t.c_str(),(int)t.size(),&r,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        GdiFlush();
        for(int j=0;j<H;j++) for(int i=0;i<W;i++){ u32 v=0; for(int q=0;q<Q;q++) for(int p=0;p<Q;p++) v+=bits[(j*Q+q)*W*Q+i*Q+p]>>8&255; if(v) c.Dot(X+i,Y+j,rgb,a*v/(255.f*Q*Q)); }
        SelectObject(dc,of); DeleteObject(f); SelectObject(dc,ob); DeleteObject(bm); }
    void Back(float a,float edge){ for(int y=0;y<c.h;y++) for(int x=0;x<c.w;x++){ float e=edge*s, fx=Sm((std::min)(x+.5f,c.w-x-.5f)/e), fy=Sm((std::min)(y+.5f,c.h-y-.5f)/e); c.Dot(x,y,0x140D09,a*fx*fy); } }
    void Rule(float y,float half,bool gem){ int Y=(int)(y*s), C=c.w/2, L=(int)(half*s), t=(std::max)(1,(int)(s+.3f)); // a line fading outwards, with a small diamond
        for(int i=-L;i<=L;i++) if(!gem||abs(i)>(int)(14*s)) for(int k=0;k<t;k++) c.Dot(C+i,Y+k,GOLD,.6f*(1-(float)abs(i)/L));
        if(gem){ float R=6*s; for(int j=-(int)R-1;j<=R+1;j++) for(int i=-(int)R-1;i<=R+1;i++) c.Dot(C+i,Y+j,GOLD,R-(abs(i)+abs(j))+.5f); } }
    void Dot(float x,float y,float r,u32 rgb,float a){ float X=x*s,Y=y*s,R=r*s; for(int j=(int)(Y-R-2);j<=Y+R+2;j++) for(int i=(int)(X-R-2);i<=X+R+2;i++){ float d=sqrtf((i+.5f-X)*(i+.5f-X)+(j+.5f-Y)*(j+.5f-Y)); c.Dot(i,j,GOLD,(R+1.2f*s-d+.5f)*a); c.Dot(i,j,rgb,(R-d+.5f)*a); } } // a spot of colour with a thin gold edge
    void Glow(float y,float h){ int a=(int)(y*s),b=(int)((y+h)*s); for(int j=a;j<b;j++) for(int i=0;i<c.w;i++){ float d=fabsf(i-c.w*.5f)/(c.w*.42f), v=fabsf(j-(a+b)*.5f)/((b-a)*.5f); if(d<1&&v<1) c.Dot(i,j,GOLD,.20f*(1-d*d)*(1-v*v)); } } };
static void DrawPanel(Canvas& c,const Model& m,float s){
    const float W=640, more=(m.items.size()-3)*50.f; c.Size((int)(W*s),(int)((660+more)*s)); Painter p(c,s); p.Back(.86f,46);
    p.Text(T_TITLE,40,52,W-80,31,GOLD,1,DT_CENTER,false,5); p.Rule(116,220,true);
    float y=142; for(size_t i=0;i<m.items.size();i++,y+=50){ bool sel=(int)i==m.sel; if(sel) p.Glow(y,46); p.Text(m.items[i].text,60,y+3,W-120,26,!m.items[i].on?DIM:sel?PALE:GOLD,m.items[i].on?1.f:.6f,DT_CENTER);
        if(m.items[i].colour>=0){ p.Dot(198,y+23,9,ROBE[m.items[i].colour],1); if(sel){ p.Text(L"\x2039",140,y+2,30,28,PALE,1,DT_CENTER); p.Text(L"\x203A",470,y+2,30,28,PALE,1,DT_CENTER); } } }
    p.Rule(314+more,220,false); wchar_t n[32]; swprintf_s(n,m.count?L"%s   %d / %d":L"%s",T_PARTY,m.count,party::Limit()); p.Text(n,60,328+more,W-120,22,GOLD,.9f,DT_CENTER);
    y=370+more; for(auto& r:m.rows){ if(party::Limit()>2) p.Dot(74,y+17,7,ROBE[r.colour],1); p.Text(r.name,90,y,290,23,PALE,1); p.Text(r.state,380,y+2,170,20,r.tone==2?RED:r.tone==1?GOLD:DIM,1,DT_RIGHT,true); y+=39; }
    p.Text(m.head,60,y,W-120,21,DIM,1,DT_CENTER,true);
    p.Text(m.notice,50,542+more,W-100,21,PALE,1,DT_CENTER); p.Text(T_KEYS,60,582+more,W-120,17,DIM,.9f,DT_CENTER); }
static void DrawToast(Canvas& c,const Model& m,float s){ float w; { Canvas k; Painter p(k,s); w=p.Width(m.notice,24)/s+120; } w=(std::min)(w,1000.f); c.Size((int)(w*s),(int)(84*s)); Painter p(c,s); p.Back(.78f,28); p.Text(m.notice,30,23,w-60,24,PALE,1,DT_CENTER); }

// ---- showing it: drawn into the finished frame just before the game shows it -----
template<class T> static void Drop(T*& p){ if(p) p->Release(); p=0; }
static ID3D11Device* D; static ID3D11DeviceContext* X; static ID3D11VertexShader* VS; static ID3D11PixelShader* PS; static ID3D11Buffer* CB; static ID3D11BlendState* BS; static ID3D11RasterizerState* RS;
static ID3D11Texture2D* TX; static ID3D11ShaderResourceView* SV; static Canvas g_pic; static bool g_picPanel;
static void DropAll(){ Drop(SV); Drop(TX); Drop(RS); Drop(BS); Drop(CB); Drop(PS); Drop(VS); Drop(X); Drop(D); }
static bool Prepare(ID3D11Device* d){
    if(D==d) return X!=0; DropAll(); D=d; d->AddRef();
    D3D11_BUFFER_DESC b={32,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER}; D3D11_RASTERIZER_DESC r={D3D11_FILL_SOLID,D3D11_CULL_NONE}; D3D11_BLEND_DESC l={};
    l.RenderTarget[0]={TRUE,D3D11_BLEND_ONE,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,D3D11_BLEND_ONE,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,7};
    bool ok=SUCCEEDED(d->CreateVertexShader(g_vs,sizeof g_vs,0,&VS))&&SUCCEEDED(d->CreatePixelShader(g_ps,sizeof g_ps,0,&PS))&&SUCCEEDED(d->CreateBuffer(&b,0,&CB))
        &&SUCCEEDED(d->CreateBlendState(&l,&BS))&&SUCCEEDED(d->CreateRasterizerState(&r,&RS))&&SUCCEEDED(d->CreateDeferredContext(0,&X));
    if(!ok) Drop(X); Log("[menu] drawing %s",ok?"ready":"unavailable"); return ok; }
static void Frame(IDXGISwapChain* sc){
    Model m; { Lock l; m=g_model; } m.open=m.open&&g_open; bool want=m.open||!m.notice.empty();
    static float fade; static ULONGLONG last; ULONGLONG now=GetTickCount64(); float dt=(std::min)((now-last)/200.f,.25f); last=now;
    fade=want?(std::min)(1.f,fade+dt):(std::max)(0.f,fade-dt); if(fade<=0) return;
    ID3D11Device* d=0; if(FAILED(sc->GetDevice(__uuidof(ID3D11Device),(void**)&d))) return; bool ok=Prepare(d); d->Release(); if(!ok) return;
    ID3D11Texture2D* bb=0; if(FAILED(sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&bb))) return; D3D11_TEXTURE2D_DESC bd; bb->GetDesc(&bd);
    static Model drawn; static u32 dw,dh; if(want&&(!(drawn==m)||dw!=bd.Width||dh!=bd.Height||!SV)){
        float s=(std::max)(.5f,(std::min)(bd.Height/1080.f,bd.Width/1280.f)); if(m.open) DrawPanel(g_pic,m,s); else DrawToast(g_pic,m,s);
        Drop(SV); Drop(TX); D3D11_TEXTURE2D_DESC t={(UINT)g_pic.w,(UINT)g_pic.h,1,1,DXGI_FORMAT_B8G8R8A8_UNORM,{1,0},D3D11_USAGE_IMMUTABLE,D3D11_BIND_SHADER_RESOURCE}; D3D11_SUBRESOURCE_DATA sd={g_pic.px.data(),(UINT)g_pic.w*4};
        if(SUCCEEDED(D->CreateTexture2D(&t,&sd,&TX))) D->CreateShaderResourceView(TX,0,&SV); static bool told; if(!told){ told=true; Log("[menu] frame %ux%u format %d samples %u",bd.Width,bd.Height,bd.Format,bd.SampleDesc.Count); }
        drawn=m; dw=bd.Width; dh=bd.Height; g_picPanel=m.open; }
    ID3D11RenderTargetView* rt=0; if(SV&&SUCCEEDED(D->CreateRenderTargetView(bb,0,&rt))){
        float x=(float)((int)(bd.Width-g_pic.w)/2), y=g_picPanel?(float)((int)(bd.Height-g_pic.h)/2):(float)(int)(bd.Height*.86f-g_pic.h/2), W=(float)bd.Width, H=(float)bd.Height;
        float c[8]={x/W*2-1,1-y/H*2,(x+g_pic.w)/W*2-1,1-(y+g_pic.h)/H*2,x,y,Sm(fade),0}; X->UpdateSubresource(CB,0,0,c,0,0);
        D3D11_VIEWPORT v={0,0,W,H,0,1}; X->RSSetViewports(1,&v); X->RSSetState(RS); X->OMSetRenderTargets(1,&rt,0); X->OMSetBlendState(BS,0,~0u); X->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        X->VSSetShader(VS,0,0); X->VSSetConstantBuffers(0,1,&CB); X->PSSetShader(PS,0,0); X->PSSetConstantBuffers(0,1,&CB); X->PSSetShaderResources(0,1,&SV); X->Draw(4,0);
        ID3D11CommandList* cl=0; if(SUCCEEDED(X->FinishCommandList(FALSE,&cl))){ ID3D11DeviceContext* im=0; D->GetImmediateContext(&im); im->ExecuteCommandList(cl,TRUE); im->Release(); cl->Release(); } // TRUE: the game's own drawing state is put back
        rt->Release(); }
    bb->Release(); }

// Names on the end screen that the game's font has no letters for: white, fading as the game says, each its own little picture.
struct Line { Str text; float x,y,size,room,alpha,aspect; ULONGLONG when; }; static Line g_line[16]; // guarded by Lock
void menu::Name(int i,const char* t,float x,float y,float size,float room,float alpha,float aspect){ if(!g_on||i<0||i>=16) return; Str w=Wide(t); Lock l; g_line[i]={w,x,y,size,room,alpha,aspect,GetTickCount64()}; }
static void Quad(ID3D11RenderTargetView* rt,ID3D11ShaderResourceView* v,float x,float y,float w,float h,float W,float H,float fade){
    float c[8]={x/W*2-1,1-y/H*2,(x+w)/W*2-1,1-(y+h)/H*2,x,y,fade,0}; X->UpdateSubresource(CB,0,0,c,0,0);
    D3D11_VIEWPORT p={0,0,W,H,0,1}; X->RSSetViewports(1,&p); X->RSSetState(RS); X->OMSetRenderTargets(1,&rt,0); X->OMSetBlendState(BS,0,~0u); X->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    X->VSSetShader(VS,0,0); X->VSSetConstantBuffers(0,1,&CB); X->PSSetShader(PS,0,0); X->PSSetConstantBuffers(0,1,&CB); X->PSSetShaderResources(0,1,&v); X->Draw(4,0);
    ID3D11CommandList* cl=0; if(SUCCEEDED(X->FinishCommandList(FALSE,&cl))){ ID3D11DeviceContext* im=0; D->GetImmediateContext(&im); im->ExecuteCommandList(cl,TRUE); im->Release(); cl->Release(); } } // TRUE: the game's own drawing state is put back
static ID3D11ShaderResourceView* Picture(const Canvas& c){
    ID3D11Texture2D* t=0; ID3D11ShaderResourceView* v=0; D3D11_TEXTURE2D_DESC d={(UINT)c.w,(UINT)c.h,1,1,DXGI_FORMAT_B8G8R8A8_UNORM,{1,0},D3D11_USAGE_IMMUTABLE,D3D11_BIND_SHADER_RESOURCE}; D3D11_SUBRESOURCE_DATA s={c.px.data(),(UINT)c.w*4};
    if(SUCCEEDED(D->CreateTexture2D(&d,&s,&t))){ D->CreateShaderResourceView(t,0,&v); t->Release(); } return v; }
static void Names(IDXGISwapChain* sc){
    Line now[16]; bool any=false; ULONGLONG t=GetTickCount64(); { Lock l; for(int i=0;i<16;i++){ now[i]=g_line[i]; if(t-now[i].when>150) now[i].text.clear(); any|=!now[i].text.empty(); } }
    static struct { Str text; u32 h,room; int w; ID3D11Device* on; ID3D11ShaderResourceView* v; } pic[16]; if(!any){ for(auto& p:pic) if(p.v){ Drop(p.v); p.text.clear(); } return; }
    ID3D11Device* d=0; if(FAILED(sc->GetDevice(__uuidof(ID3D11Device),(void**)&d))) return; bool ok=Prepare(d); d->Release(); if(!ok) return;
    ID3D11Texture2D* bb=0; if(FAILED(sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&bb))) return; D3D11_TEXTURE2D_DESC bd; bb->GetDesc(&bd); ID3D11RenderTargetView* rt=0;
    if(SUCCEEDED(D->CreateRenderTargetView(bb,0,&rt))){ float W=(float)bd.Width,H=(float)bd.Height; for(int i=0;i<16;i++) if(!now[i].text.empty()){
        const Line& n=now[i]; auto& p=pic[i]; float ux=W/2/n.aspect, uy=H/2; /* pixels in one of the game's units */ u32 h=(u32)(n.size*uy+.5f), room=(u32)(n.room*ux); if(!(n.aspect>.1f)||h<4||room<8) continue;
        if(!p.v||p.on!=D||p.text!=n.text||p.h!=h||p.room!=room){ Drop(p.v); Canvas c; float s=1; { Painter m(c,1); m.face=L"Segoe UI Semilight"; int w=m.Width(n.text,(float)h)+2; if(w>(int)room) s=(float)room/w; w=(int)(w*s)+4; c.Size(w,(int)(h*1.5f)); m.Text(n.text,0,1.05f*h*(1-s),(float)w,h*s,0xffffff,1); /* narrowed: still on its line */ }
            p.v=Picture(c); p.text=n.text; p.h=h; p.room=room; p.w=c.w; p.on=D; }
        if(p.v) Quad(rt,p.v,(float)(int)(W/2+n.x*ux),(float)(int)(H/2-n.y*uy-h*1.15f),(float)p.w,(float)(int)(h*1.5f),W,H,n.alpha); } rt->Release(); }
    bb->Release(); }

static HRESULT (STDMETHODCALLTYPE *rPresent)(IDXGISwapChain*,UINT,UINT); static HRESULT (STDMETHODCALLTYPE *rSwap)(IDXGIFactory*,IUnknown*,DXGI_SWAP_CHAIN_DESC*,IDXGISwapChain**);
static HRESULT (WINAPI *rFactory)(REFIID,void**); static decltype(&D3D11CreateDeviceAndSwapChain) rDevSwap;
static void Slot(void* o,int i,void* hook,void** real){ void** v=*(void***)o; if(v[i]==hook) return; DWORD p; if(!VirtualProtect(v+i,8,PAGE_READWRITE,&p)) return; *real=v[i]; v[i]=hook; VirtualProtect(v+i,8,p,&p); }
// Movement in jerks with "60 FPS" on the counter: a frame that comes late does not show in an average. Late = more than one and a half times 1/60 s after the last one.
// Each one worse than 45 ms is written down (at most eight a minute), and a line every minute: how many, the worst, and where the time went: "game" before the frame was handed over, "screen" waiting for the
// graphics card and the monitor, "mod" its own work with the party, "net" the game's network.
double menu::g_modMs, menu::g_netMs;
double menu::Clock(){ static LARGE_INTEGER f; if(!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart*1000./f.QuadPart; }
// The sound crackled all the time with three (real Steam, 2026-12-31): the same report says how many sounds play at once (all / really mixed, the game allows 320) and how much of its time the sound
// engine needs (percent; near 100 it cannot keep up and crackles). FMOD's system lies at [0x3cdd9e0].
static bool Sounds(int& all,int& real,float& dsp,float& total){
    typedef int(*Playing)(void*,int*,int*); typedef int(*Usage)(void*,float*,float*,float*,float*,float*); static HMODULE m=GetModuleHandleA("fmod64.dll"); if(!m) return false;
    static Playing p=(Playing)GetProcAddress(m,"?getChannelsPlaying@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEAH0@Z"); static Usage u=(Usage)GetProcAddress(m,"?getCPUUsage@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEAM0000@Z");
    void** o=*(void***)((BYTE*)GetModuleHandleA(0)+0x3cdd9e0); if(!p||!u||!o||!*o) return false; float a,b,c; return !p(*o,&all,&real)&&!u(*o,&dsp,&a,&b,&c,&total); }
static void Late(double in,double out){
    static int most,mixed,frame; static float load; if(++frame%6==0){ int a=0,b=0; float d=0,t=0; if(Sounds(a,b,d,t)){ most=(std::max)(most,a); mixed=(std::max)(mixed,b); load=(std::max)(load,d); } static const char* fast=getenv("JT_SOUNDLOG"); if(fast&&frame%120==0) Log("[sound] now %d, mixed %d, load %.1f, in all %.1f",a,b,d,t); }
    static double lastIn,lastOut,from,worst,sum,mod,net; static int n,late,byGame,byScreen,told; double all=in-lastIn,game=in-lastOut,wait=lastOut-lastIn; bool first=!lastIn; lastIn=in; lastOut=out; double m=menu::g_modMs,w=menu::g_netMs; menu::g_modMs=menu::g_netMs=0;
    if(first||all>1500){ from=in; n=late=byGame=byScreen=told=0; worst=sum=mod=net=0; return; } // the start, or a level was loading
    n++; sum+=all; mod=(std::max)(mod,m); net=(std::max)(net,w);
    if(all>25){ late++; worst=(std::max)(worst,all); (game>wait?byGame:byScreen)++; if(all>45&&told++<8) Log("[frames] one took %.0f ms: game %.0f, screen %.0f; mod %.1f, net %.1f",all,game,wait,m,w); }
    if(in-from<60000) return; Log("[frames] a minute: %d frames, mean %.2f ms, late %d (game %d, screen %d), worst %.0f ms; at most: mod %.1f, net %.1f; sounds %d, mixed %d, load %.0f%%",n,sum/n,late,byGame,byScreen,worst,mod,net,most,mixed,load); most=mixed=0; load=0; from=in; n=late=byGame=byScreen=told=0; worst=sum=mod=net=0; }
static HRESULT STDMETHODCALLTYPE hPresent(IDXGISwapChain* s,UINT i,UINT f){ if(f&DXGI_PRESENT_TEST) return rPresent(s,i,f); Names(s); Frame(s); double in=menu::Clock(); HRESULT r=rPresent(s,i,f); Late(in,menu::Clock()); return r; }
static void Watch(IDXGISwapChain* s){ if(!s) return; Slot(s,8,(void*)hPresent,(void**)&rPresent); Log("[menu] watching frames"); }
static HRESULT STDMETHODCALLTYPE hSwap(IDXGIFactory* f,IUnknown* d,DXGI_SWAP_CHAIN_DESC* c,IDXGISwapChain** o){ HRESULT r=rSwap(f,d,c,o); if(SUCCEEDED(r)&&o) Watch(*o); return r; }
static HRESULT WINAPI hFactory(REFIID i,void** o){ HRESULT r=rFactory(i,o); if(SUCCEEDED(r)&&o&&*o) Slot(*o,10,(void*)hSwap,(void**)&rSwap); return r; }
static HRESULT WINAPI hDevSwap(IDXGIAdapter* a,D3D_DRIVER_TYPE t,HMODULE m,UINT f,const D3D_FEATURE_LEVEL* l,UINT n,UINT v,const DXGI_SWAP_CHAIN_DESC* c,IDXGISwapChain** s,ID3D11Device** d,D3D_FEATURE_LEVEL* g,ID3D11DeviceContext** x){
    HRESULT r=rDevSwap(a,t,m,f,l,n,v,c,s,d,g,x); if(SUCCEEDED(r)&&s) Watch(*s); return r; }

bool menu::Install(PatchFn P){
    InitializeCriticalSection(&Lock::c); g_on=true;
    bool ok=P("dxgi.dll","CreateDXGIFactory",(void*)hFactory,(void**)&rFactory)&P("d3d11.dll","D3D11CreateDeviceAndSwapChain",(void*)hDevSwap,(void**)&rDevSwap); if(!ok) return false;
    ok&=P("USER32.dll","PeekMessageA",(void*)hPeek,(void**)&rPeek); ok&=P("USER32.dll","GetRawInputData",(void*)hRaw,(void**)&rRaw); ok&=P("USER32.dll","GetAsyncKeyState",(void*)hAsync,(void**)&rAsync);
    ok&=P("USER32.dll","GetCursorPos",(void*)hCursor,(void**)&rCursor); ok&=P("XINPUT9_1_0.dll","XInputGetState",(void*)hXInput,(void**)&rXInput); ok&=P("libScePad.dll","scePadReadState",(void*)hSce,(void**)&rSce); return ok; }
