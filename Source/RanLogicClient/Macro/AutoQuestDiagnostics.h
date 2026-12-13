#pragma once
#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <algorithm>
#include <cstdint>
#include <string>

// Per-process Auto Quest diagnostics. Never records account names, credentials,
// chat, inventory contents, or packet payloads. Logging failure never affects play.
namespace gsautoquestdiag {
struct State {
    HANDLE file;
    bool attempted;
    unsigned bytes;
    unsigned sequence;
    State():file(INVALID_HANDLE_VALUE),attempted(false),bytes(0),sequence(0){}
    ~State(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
};
inline State& Get(){static State state;return state;}
inline void Write(const char* line,unsigned length) noexcept {
    try{
        State& state=Get();
        if(!state.attempted){
            state.attempted=true;
            wchar_t module[1024]={};const DWORD count=GetModuleFileNameW(NULL,module,1024);
            if(!count||count>=1024)return;
            std::wstring folder(module,count);const std::wstring::size_type slash=folder.find_last_of(L"\\/");
            if(slash==std::wstring::npos)return;folder.resize(slash);folder+=L"\\log";
            if(!CreateDirectoryW(folder.c_str(),NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
            SYSTEMTIME local;GetLocalTime(&local);wchar_t name[192]={};
            std::swprintf(name,192,L"\\AutoQuestDiag-%04u%02u%02u-%02u%02u%02u-%03u-PID%lu-T%llu.txt",
                local.wYear,local.wMonth,local.wDay,local.wHour,local.wMinute,local.wSecond,
                local.wMilliseconds,GetCurrentProcessId(),GetTickCount64());
            state.file=CreateFileW((folder+name).c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            if(state.file==INVALID_HANDLE_VALUE)return;
            const char header[]="[GS_AUTO_QUEST] version=quest-window-r8 file_limit=4194304 no_account_or_packet_payload\r\n";
            DWORD done=0;WriteFile(state.file,header,sizeof(header)-1,&done,NULL);FlushFileBuffers(state.file);state.bytes=done;
        }
        if(state.file==INVALID_HANDLE_VALUE)return;
        if(state.bytes+length>4194304){
            const char limit[]="[GS_AUTO_QUEST] log_limit_reached; automation remains enabled\r\n";DWORD done=0;
            WriteFile(state.file,limit,sizeof(limit)-1,&done,NULL);CloseHandle(state.file);state.file=INVALID_HANDLE_VALUE;return;
        }
        DWORD done=0;if(!WriteFile(state.file,line,length,&done,NULL)){CloseHandle(state.file);state.file=INVALID_HANDLE_VALUE;return;}
        FlushFileBuffers(state.file);
        state.bytes+=done;
    }catch(...){}
}
inline void Record(const char* event,const char* reason,int sessionState,bool owned,
    std::uint32_t questId,std::uint32_t questStep,std::uint32_t mapId,
    bool travel,std::uint32_t travelMap,unsigned indexed,unsigned total,unsigned rewardAttempts) noexcept {
    State& state=Get();char line[768]={};
    const int length=std::snprintf(line,sizeof(line),
        "[GS_AUTO_QUEST] tick=%llu seq=%u event=%s state=%d owned=%u quest=%u step=%u map=%u travel=%u travel_map=%u index=%u/%u reward_attempts=%u reason=%s\r\n",
        GetTickCount64(),++state.sequence,event?event:"unknown",sessionState,owned?1u:0u,questId,questStep,mapId,
        travel?1u:0u,travelMap,indexed,total,rewardAttempts,reason?reason:"");
    if(length>0)Write(line,static_cast<unsigned>((std::min)(length,static_cast<int>(sizeof(line)-1))));
}
}
