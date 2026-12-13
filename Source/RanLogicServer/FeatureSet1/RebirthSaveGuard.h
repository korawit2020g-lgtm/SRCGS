#pragma once
#include <windows.h>
namespace gsfeature {
class RebirthSaveLocks {
    CRITICAL_SECTION locks[64];
public:
    RebirthSaveLocks() { for (int i=0;i<64;++i) InitializeCriticalSection(&locks[i]); }
    ~RebirthSaveLocks() { for (int i=0;i<64;++i) DeleteCriticalSection(&locks[i]); }
    CRITICAL_SECTION* Get(unsigned id) { return &locks[id % 64]; }
};
inline RebirthSaveLocks& RebirthLocks() { static RebirthSaveLocks locks; return locks; }
class RebirthSaveGuard {
    CRITICAL_SECTION* lock;
    RebirthSaveGuard(const RebirthSaveGuard&);
    RebirthSaveGuard& operator=(const RebirthSaveGuard&);
public:
    explicit RebirthSaveGuard(unsigned id) : lock(RebirthLocks().Get(id)) { EnterCriticalSection(lock); }
    ~RebirthSaveGuard() { LeaveCriticalSection(lock); }
};
}
