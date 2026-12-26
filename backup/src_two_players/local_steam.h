// Local test transport: replaces Steam lobbies and P2P with shared memory,
// so several game copies on one PC see each other as different players.
#pragma once
#include <windows.h>
#include <stdint.h>
void Log(const char* fmt, ...);
namespace local {
bool Init(int instance);                 // instance: 1..4
uint64_t SelfId();
void Invite(uint64_t lobby);             // test stand-in for the overlay: the copy in JT_INVITE accepts at once
void Poke(int copy);                     // send a raw dial packet, as a stranger would
void* Matchmaking();                     // ISteamMatchmaking009
void* Networking();                      // ISteamNetworking005
void* WrapUser(void* real);              // GetSteamID -> SelfId
void* WrapFriends(void* real);          // distinct names for test players
void* WrapStats(void* real);             // achievements never reach Steam
bool RegisterCallback(void* cb, int id); // true if handled here
bool UnregisterCallback(void* cb);
bool RegisterCallResult(void* cb, uint64_t call);
bool UnregisterCallResult(void* cb, uint64_t call);
void Pump();                             // call from SteamAPI_RunCallbacks
}
