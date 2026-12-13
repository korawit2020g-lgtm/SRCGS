#pragma once
#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <algorithm>
#include <string>

// UI-thread click diagnostics only. Never log account names, credentials or packet payloads.
// Each process/run owns a separate file. Holding the mouse is sampled at most twice per second.
namespace gsmovediag {
struct State {
    HANDLE file=INVALID_HANDLE_VALUE;
    bool attempted=false,active=false;
    unsigned sequence=0,raw=0,bytes=0;
    int mouseX=-1,mouseY=-1;
    unsigned uiBlockId=0;
    char uiBlockReason[64]="none";
    ULONGLONG tick=0,lastFrame=0,lastHeld=0,gap=0;
    ~State(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
};
inline State& Get(){static State state;return state;}
// UI routing runs before Input. Carry only the current UI frame's actual veto.
inline void UiFrameReset() noexcept {
    State& s=Get();s.uiBlockId=0;std::snprintf(s.uiBlockReason,sizeof(s.uiBlockReason),"none");
}
inline void UiBlocked(unsigned id,const char* reason) noexcept {
    State& s=Get();s.uiBlockId=id;
    std::snprintf(s.uiBlockReason,sizeof(s.uiBlockReason),"%s",reason?reason:"unknown");
}
inline void Write(const char* line,unsigned length) noexcept {
    try{
        State& s=Get();
        if(!s.attempted){
            s.attempted=true;
            wchar_t module[1024]={};
            const DWORD count=GetModuleFileNameW(NULL,module,1024);
            if(!count||count>=1024)return;
            std::wstring folder(module,count);
            const auto slash=folder.find_last_of(L"\\/");if(slash==std::wstring::npos)return;
            folder.resize(slash);folder+=L"\\log";
            if(!CreateDirectoryW(folder.c_str(),NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
            SYSTEMTIME local;GetLocalTime(&local);wchar_t name[160]={};
            std::swprintf(name,160,L"\\MovementDiag-%04u%02u%02u-%02u%02u%02u-%03u-PID%lu-T%llu.txt",
                local.wYear,local.wMonth,local.wDay,local.wHour,local.wMinute,local.wSecond,
                local.wMilliseconds,GetCurrentProcessId(),GetTickCount64());
            const std::wstring path=folder+name;
            s.file=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            if(s.file==INVALID_HANDLE_VALUE)return;
            const char header[]="[GS_MOVEMENT] version=click-v2 file_limit=16777216 held_sample_ms=500 no_account_or_packet_payload\r\n";
            DWORD done=0;WriteFile(s.file,header,sizeof(header)-1,&done,NULL);s.bytes=done;
        }
        if(s.file==INVALID_HANDLE_VALUE)return;
        if(s.bytes+length>16777216){
            const char limit[]="[GS_MOVEMENT] log_limit_reached; movement remains enabled\r\n";DWORD done=0;
            WriteFile(s.file,limit,sizeof(limit)-1,&done,NULL);CloseHandle(s.file);s.file=INVALID_HANDLE_VALUE;return;
        }
        DWORD done=0;
        if(!WriteFile(s.file,line,length,&done,NULL)){CloseHandle(s.file);s.file=INVALID_HANDLE_VALUE;return;}
        s.bytes+=done;
    }catch(...){} // Diagnostics must never reject a movement request.
}
inline void Record(const char* stage,const char* reason,unsigned moveState=0,const D3DXVECTOR3* target=NULL) noexcept {
    State& s=Get();if(!s.active)return;
    char line[512]={};
    const int length=std::snprintf(line,sizeof(line),
        "[GS_MOVEMENT] tick=%llu seq=%u frame_gap_ms=%llu raw=0x%02X mouse=%d,%d move=0x%02X stage=%s reason=%s ui_block_id=%u ui_block_reason=%s target=%d pos=%.2f,%.2f,%.2f\r\n",
        s.tick,s.sequence,s.gap,s.raw,s.mouseX,s.mouseY,moveState,stage,reason,s.uiBlockId,s.uiBlockReason,target?1:0,
        target?target->x:0.0f,target?target->y:0.0f,target?target->z:0.0f);
    if(length>0)Write(line,static_cast<unsigned>((std::min)(length,static_cast<int>(sizeof(line)-1))));
}
class Scope {
public:
    explicit Scope(unsigned raw,int mouseX=-1,int mouseY=-1) noexcept {
        State& s=Get();s.tick=GetTickCount64();s.gap=s.lastFrame?s.tick-s.lastFrame:0;s.lastFrame=s.tick;s.raw=raw;
        s.mouseX=mouseX;s.mouseY=mouseY;
        const bool edge=(raw&(0x02|0x10|0x20))!=0;
        const bool held=(raw&(0x04|0x08))!=0;
        s.active=edge||(held&&(!s.lastHeld||s.tick-s.lastHeld>=500));
        if(s.active){s.lastHeld=s.tick;++s.sequence;Record("input","mouse_sample");}
    }
    ~Scope(){Get().active=false;}
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
}
