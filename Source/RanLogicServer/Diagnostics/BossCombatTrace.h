#pragma once
#include <Windows.h>
#include <cstdio>
#include <cwchar>
#include <exception>
#include <new>

#ifndef GS_BOSS_TRACE_MAX_BYTES
#define GS_BOSS_TRACE_MAX_BYTES (8u*1024u*1024u)
#endif

namespace gsbosstrace {
struct LastErrorGuard {
    DWORD value;
    LastErrorGuard() noexcept : value(GetLastError()) {}
    ~LastErrorGuard() noexcept { SetLastError(value); }
};

#pragma warning(push)
#pragma warning(disable:4996)
inline bool Unwinding() noexcept { return std::uncaught_exception(); }
#pragma warning(pop)

// External-linkage inline singleton: all instrumented translation units share
// the same lock, sequence and file pair within this FieldServer process.
class State {
    CRITICAL_SECTION m_lock;
    bool m_lockReady,m_disabled;
    HANDLE m_file;
    wchar_t m_directory[MAX_PATH];
    DWORD m_pid;
    ULONGLONG m_runTick,m_sequence,m_bytes;
    unsigned m_slot;

    static bool Directory(const wchar_t* path) noexcept {
        if(CreateDirectoryW(path,NULL))return true;
        const DWORD attributes=GetFileAttributesW(path);
        return attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&FILE_ATTRIBUTE_DIRECTORY)!=0;
    }
    bool Open(unsigned slot) noexcept {
        wchar_t path[MAX_PATH];
        if(_snwprintf_s(path,_countof(path),_TRUNCATE,L"%s\\BossCombat_%lu_%llu_%u.log",
            m_directory,static_cast<unsigned long>(m_pid),static_cast<unsigned long long>(m_runTick),slot)<0)return false;
        if(m_file!=INVALID_HANDLE_VALUE){CloseHandle(m_file);m_file=INVALID_HANDLE_VALUE;}
        m_file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
        if(m_file==INVALID_HANDLE_VALUE)return false;
        m_slot=slot;m_bytes=0;
        char header[192];
        const int length=_snprintf_s(header,sizeof(header),_TRUNCATE,
            "BossCombatTrace schema=1 pid=%lu run_tick=%llu max_bytes=%u\r\n",
            static_cast<unsigned long>(m_pid),static_cast<unsigned long long>(m_runTick),
            static_cast<unsigned>(GS_BOSS_TRACE_MAX_BYTES));
        if(length<=0||static_cast<unsigned>(length)>GS_BOSS_TRACE_MAX_BYTES)return false;
        DWORD written=0;
        if(!WriteFile(m_file,header,static_cast<DWORD>(length),&written,NULL)||written!=static_cast<DWORD>(length))return false;
        m_bytes=written;return true;
    }
    void Disable() noexcept {
        m_disabled=true;
        if(m_file!=INVALID_HANDLE_VALUE){CloseHandle(m_file);m_file=INVALID_HANDLE_VALUE;}
    }
public:
    State() noexcept : m_lockReady(false),m_disabled(false),m_file(INVALID_HANDLE_VALUE),
        m_pid(GetCurrentProcessId()),m_runTick(GetTickCount64()),m_sequence(0),m_bytes(0),m_slot(0) {
        m_directory[0]=0;
        m_lockReady=InitializeCriticalSectionAndSpinCount(&m_lock,1000)!=FALSE;
        if(!m_lockReady){m_disabled=true;return;}
        wchar_t application[MAX_PATH];
        const DWORD length=GetModuleFileNameW(NULL,application,_countof(application));
        if(!length||length>=_countof(application)){m_disabled=true;return;}
        wchar_t* slash=wcsrchr(application,L'\\');
        if(!slash){m_disabled=true;return;}*slash=0;
        wchar_t logDirectory[MAX_PATH];
        if(_snwprintf_s(logDirectory,_countof(logDirectory),_TRUNCATE,L"%s\\log",application)<0||
            _snwprintf_s(m_directory,_countof(m_directory),_TRUNCATE,L"%s\\BossCombat",logDirectory)<0||
            !Directory(logDirectory)||!Directory(m_directory)||!Open(0))Disable();
    }
    ~State() noexcept {
        if(m_file!=INVALID_HANDLE_VALUE)CloseHandle(m_file);
        if(m_lockReady)DeleteCriticalSection(&m_lock);
    }
    void Write(const char* phase,DWORD nativeID,DWORD gaeaID,DWORD mapID,DWORD playerDB,
        DWORD skillID,unsigned detail,DWORD otherGaea,bool unwind) noexcept {
        if(!m_lockReady)return;
        EnterCriticalSection(&m_lock);
        if(m_disabled){LeaveCriticalSection(&m_lock);return;}
        char safePhase[64];unsigned p=0;
        if(phase)for(;p+1<sizeof(safePhase)&&phase[p];++p){
            const unsigned char c=static_cast<unsigned char>(phase[p]);
            safePhase[p]=c>=33&&c<=126&&c!='='?static_cast<char>(c):'_';
        }
        safePhase[p]=0;
        SYSTEMTIME time;GetSystemTime(&time);
        char line[768];
        const int length=_snprintf_s(line,sizeof(line),_TRUNCATE,
            "utc=%04u-%02u-%02uT%02u:%02u:%02u.%03uZ seq=%llu tick=%llu pid=%lu tid=%lu phase=%s native=%lu mid=%u sid=%u gaea=%lu map=%lu map_mid=%u map_sid=%u player_db=%lu skill=%lu detail=%u other_gaea=%lu unwind=%u\r\n",
            time.wYear,time.wMonth,time.wDay,time.wHour,time.wMinute,time.wSecond,time.wMilliseconds,
            static_cast<unsigned long long>(++m_sequence),static_cast<unsigned long long>(GetTickCount64()),
            static_cast<unsigned long>(m_pid),static_cast<unsigned long>(GetCurrentThreadId()),safePhase,
            static_cast<unsigned long>(nativeID),static_cast<unsigned>(LOWORD(nativeID)),static_cast<unsigned>(HIWORD(nativeID)),
            static_cast<unsigned long>(gaeaID),static_cast<unsigned long>(mapID),
            static_cast<unsigned>(LOWORD(mapID)),static_cast<unsigned>(HIWORD(mapID)),
            static_cast<unsigned long>(playerDB),static_cast<unsigned long>(skillID),detail,
            static_cast<unsigned long>(otherGaea),unwind?1u:0u);
        if(length<=0||static_cast<unsigned>(length)>GS_BOSS_TRACE_MAX_BYTES){Disable();LeaveCriticalSection(&m_lock);return;}
        if(m_bytes+static_cast<unsigned>(length)>GS_BOSS_TRACE_MAX_BYTES){
            if(!Open(m_slot^1u)){Disable();LeaveCriticalSection(&m_lock);return;}
        }
        if(m_bytes+static_cast<unsigned>(length)>GS_BOSS_TRACE_MAX_BYTES){Disable();LeaveCriticalSection(&m_lock);return;}
        DWORD written=0;
        if(!WriteFile(m_file,line,static_cast<DWORD>(length),&written,NULL)||written!=static_cast<DWORD>(length))Disable();
        else m_bytes+=written;
        LeaveCriticalSection(&m_lock);
    }
};
inline State& Instance() noexcept {
    // Do not tear down the sink during CRT shutdown while server threads may
    // still emit final records. Windows reclaims these bounded resources.
    alignas(State) static unsigned char storage[sizeof(State)];
    static State* const state=::new(static_cast<void*>(storage)) State;
    return *state;
}
inline void Write(const char* phase,DWORD nativeID,DWORD gaeaID,DWORD mapID,DWORD playerDB,
    DWORD skillID,unsigned detail,DWORD otherGaea=0xFFFFFFFFu) noexcept {
    LastErrorGuard preserve;
    Instance().Write(phase,nativeID,gaeaID,mapID,playerDB,skillID,detail,otherGaea,Unwinding());
}

class Scope {
    bool m_active;
    const char* m_end;
    DWORD m_native,m_gaea,m_map,m_player,m_skill,m_other;
    unsigned m_detail;
public:
    Scope(bool active,const char* begin,const char* end,DWORD nativeID,DWORD gaeaID,DWORD mapID,
        DWORD playerDB,DWORD skillID,unsigned detail,DWORD otherGaea=0xFFFFFFFFu) noexcept
        : m_active(active),m_end(end),m_native(nativeID),m_gaea(gaeaID),m_map(mapID),
          m_player(playerDB),m_skill(skillID),m_other(otherGaea),m_detail(detail) {
        if(m_active)Write(begin,m_native,m_gaea,m_map,m_player,m_skill,m_detail,m_other);
    }
    ~Scope() noexcept { Finish(); }
    void Finish() noexcept {
        if(!m_active)return;m_active=false;
        Write(m_end,m_native,m_gaea,m_map,m_player,m_skill,m_detail,m_other);
    }
    void Mark(const char* phase,unsigned detail) noexcept {
        if(m_active)Write(phase,m_native,m_gaea,m_map,m_player,m_skill,detail,m_other);
    }
private:
    Scope(const Scope&);
    Scope& operator=(const Scope&);
};
}
