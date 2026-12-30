// Party layer between the game and Steam. Outside a party every call goes straight to Steam. Inside a party the game
// sees one virtual meeting room that holds only the friend, and random matchmaking is off.
#pragma once
#include <stdint.h>
#include <string>
namespace party {
struct Backend {                       // real Steam, or the local test transport
    void *mm, *net, *user;             // ISteamMatchmaking009, ISteamNetworking005, ISteamUser019
    void (*regCb)(void*, int); void (*unregCb)(void*);
    void (*regRes)(void*, uint64_t); void (*unregRes)(void*, uint64_t);
    void (*invite)(uint64_t lobby);    // shows the friend picker
};
void Init(const Backend& b);
bool Ready();
void* Matchmaking(); void* Networking();   // what the game gets instead of the raw interfaces
void RegisterCallback(void* cb, int id); void UnregisterCallback(void* cb);
void RegisterCallResult(void* cb, uint64_t call); void UnregisterCallResult(void* cb, uint64_t call);
void Pump();
void Invite();                         // create the party if needed, then open the friend picker
void Join(uint64_t lobby, uint64_t host=0); void Leave(); // host: who invited; 0 = the owner of the party
void SetLevel(int level);              // the level this player walks in, -1 in the title menu or while loading
int PullTo();                          // the level this player must go to after accepting an invite, -1 = stay
bool HostAtOpening();                  // the friend to go to has just begun a journey and has not walked yet

void SetSpot(const float* p);          // a safe place beside this player while they are on the ground, or 0
bool SpotOfHost(float* p); uint64_t HostToReach(); void AtHost(); // after an invite: where to appear once on the host's level; AtHost: done
bool Active(); bool Joining(); int Limit();         // Joining: a create or join request is on its way
struct Member { uint64_t id; int state; }; int Members(Member out[3]); // state 0 linking, 1 connected, 2 silent for a while
// Robe colours: 0 red, for anybody; 1..COLOURS-1 for one player of the party at a time.
enum { COLOURS=4 }; int Colour(uint64_t who); int Wish(); bool Free(int colour); bool Choose(int colour); // Colour: what somebody wears now, 0 outside a party; Wish: my own choice, kept in a file
void Say(const char* text, uint64_t who=0); bool TakeNotice(std::string* text, uint64_t* who); // short news for the player; who: a name goes first
int Friends(uint64_t out[3]);          // the other members we have a link to
uint64_t GamePartner(); bool GameConnected(); uint64_t Self(); // GamePartner: whom the game's own two-player link belongs to
bool Send(uint64_t to, const void* d, uint32_t n, bool reliable); bool Read(uint64_t* from, void* d, uint32_t cap, uint32_t* got);
bool StaleRoom(uint64_t lobby);         // the game believes it is in this lobby, but it no longer is
const wchar_t* Status();
bool TakeJoinRefused();                // true once after a join request of the game was refused
bool TakeHangUp();                     // true once when the game must call its own Disconnect
}
void* WrapInterface(void* real, int slots, void*** vtable);
