#pragma once
#include <windows.h>
#include <cstdio>
#include <string>

namespace gsserverdiag {
// Diagnostics must not alter the OS error used by the caller.
struct PreserveError
{
    DWORD error;
    PreserveError() : error(GetLastError()) {}
    ~PreserveError() { SetLastError(error); }
};
inline std::string Format(const char* event,DWORD slot,int slotType,int operation,int error,
    DWORD bytes,DWORD lastIoAge,LONG references,bool heartbeat,int closeType=-1)
{
    MEMORYSTATUSEX memory={0}; memory.dwLength=sizeof(memory);
    const BOOL memoryValid=GlobalMemoryStatusEx(&memory);
    char line[768]={0};
    _snprintf_s(line,sizeof(line),_TRUNCATE,
        "[SERVER_NETDIAG] v=2 event=%s pid=%lu tid=%lu tick_ms=%llu slot=%lu slot_type=%d op=%d error=%d bytes=%lu last_io_attempt_age_ms=%lu io_refs=%ld heartbeat_mark=%d mem_valid=%d mem_load_pct=%lu available_mb=%llu close_type=%d",
        event,GetCurrentProcessId(),GetCurrentThreadId(),GetTickCount64(),slot,slotType,
        operation,error,bytes,lastIoAge,references,heartbeat?1:0,memoryValid?1:0,
        memoryValid?memory.dwMemoryLoad:0,memoryValid?memory.ullAvailPhys/(1024*1024):0,closeType);
    return line;
}
}
