// The multiplayer menu drawn over the game: F1, or both sticks pressed in on a gamepad.
#pragma once
#include <stdint.h>
namespace menu {
typedef bool (*PatchFn)(const char* dll, const char* name, void* hook, void** real);
bool Install(PatchFn patch);                              // from DllMain, after the test hooks
void Name(int slot,const char* text,float x,float y,float size,float room,float alpha,float aspect); // a line of the end screen, in the game's units, asked for every frame
extern double g_modMs, g_netMs;                           // the mod's own work and the game's network in this frame, for the report about late frames
double Clock();                                           // milliseconds
void Update(const char* (*nameOf)(uint64_t id));          // once a frame on the game's main thread
}
