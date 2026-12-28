#pragma once
#include <stdint.h>
namespace multi { extern const char* (*NameOf)(uint64_t); bool Install(); void WatchCrashes(); void GuardHeap(); void GuardPoint(const char*); } // more than two players in one world
