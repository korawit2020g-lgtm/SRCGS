#pragma once

#include <windows.h>
#include <share.h>
#include <cstdio>
#include <string>
#include "../../SigmaCore/Log/LogMan.h"

namespace SecurityAudit
{
    namespace Detail
    {
        struct AuditLockState
        {
            CRITICAL_SECTION cs;
            bool bInitialized;

            AuditLockState()
                : bInitialized(false)
            {
                ::InitializeCriticalSection(&cs);
                bInitialized = true;
            }
        };

        inline AuditLockState& GetLockState()
        {
            static AuditLockState s_lockState;
            return s_lockState;
        }

        inline BOOL CALLBACK InitAuditLockOnce(PINIT_ONCE, PVOID, PVOID*)
        {
            GetLockState();
            return TRUE;
        }

        inline CRITICAL_SECTION* GetAuditCriticalSection()
        {
            static INIT_ONCE s_initOnce = INIT_ONCE_STATIC_INIT;
            ::InitOnceExecuteOnce(&s_initOnce, InitAuditLockOnce, NULL, NULL);
            return &GetLockState().cs;
        }

        inline std::string GetExeDirectory()
        {
            char szModulePath[MAX_PATH] = { 0 };
            const DWORD dwLen = ::GetModuleFileNameA(NULL, szModulePath, MAX_PATH - 1);
            if (dwLen == 0)
                return std::string();

            szModulePath[MAX_PATH - 1] = '\0';
            char* pLastSlash = strrchr(szModulePath, '\\');
            if (!pLastSlash)
                pLastSlash = strrchr(szModulePath, '/');
            if (pLastSlash)
                *(pLastSlash + 1) = '\0';
            else
                szModulePath[0] = '\0';

            return std::string(szModulePath);
        }
    }

    inline void WriteAuditFile(const char* szFileName, const std::string& strLine, bool bEmitErrorLog = true)
    {
        if (!szFileName || !szFileName[0])
            return;

        SYSTEMTIME st;
        ::GetLocalTime(&st);

        char szTimestamp[32] = { 0 };
        _snprintf_s(
            szTimestamp,
            sizeof(szTimestamp),
            _TRUNCATE,
            "[%04u-%02u-%02u %02u:%02u:%02u] ",
            st.wYear,
            st.wMonth,
            st.wDay,
            st.wHour,
            st.wMinute,
            st.wSecond);

        std::string strFullPath = Detail::GetExeDirectory();
        strFullPath.append(szFileName);

        CRITICAL_SECTION* pCs = Detail::GetAuditCriticalSection();
        ::EnterCriticalSection(pCs);
        FILE* fp = _fsopen(strFullPath.c_str(), "ab", _SH_DENYNO);
        if (fp)
        {
            fwrite(szTimestamp, 1, strlen(szTimestamp), fp);
            if (!strLine.empty())
                fwrite(strLine.data(), 1, strLine.size(), fp);
            fwrite("\r\n", 1, 2, fp);
            fflush(fp);
            fclose(fp);
        }
        ::LeaveCriticalSection(pCs);

        if (bEmitErrorLog)
            sc::writeLogError(strLine);
        else
            sc::writeLogWarn(strLine);
    }

    inline void LogNetworkSecurity(const std::string& strLine)
    {
        WriteAuditFile("_network_security_audit.txt", strLine, true);
    }

    inline void LogAntiCheat(const std::string& strLine)
    {
        WriteAuditFile("_anticheat_audit.txt", strLine, true);
    }
}

inline void WriteSecurityAuditLog(const char* szFileName, const std::string& strLine)
{
    SecurityAudit::WriteAuditFile(szFileName, strLine, true);
}
