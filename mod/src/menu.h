// The multiplayer menu drawn over the game: F1, or both sticks pressed in on a gamepad.
#pragma once
#include <stdint.h>
namespace menu {
typedef bool (*PatchFn)(const char* dll, const char* name, void* hook, void** real);
bool Install(PatchFn patch);                              // from DllMain, after the test hooks
void Update(const char* (*nameOf)(uint64_t id));          // once a frame on the game's main thread
}
