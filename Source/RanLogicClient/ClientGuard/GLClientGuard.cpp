#include "../pch.h"
#include <tlhelp32.h>
#include <cctype>
#include <cstring>
#include <string>

#include "../../RanLogic/Msg/GLContrlPcMsg.h"
#include "../../RanLogic/Util/GLFileHash.h"
#include "../GLGaeaClient.h"
#include "../Stage/DxGlobalStage.h"
#include "./GLClientGuard.h"

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

namespace GLClientGuardDetail
{
    const float kProcessDebuggerScanIntervalSec = 3.0f;
    const float kSpeedhackCheckIntervalSec = 3.0f;
    const float kAlertThrottleSec = 1.0f;
    const ULONGLONG kMinWallElapsedMs = 2500ULL;
    const ULONGLONG kMaxWallElapsedMs = 30000ULL;
    const double kMaxClockDriftRatio = 1.35;
    const double kMinClockDriftRatio = 0.65;
    const int kRequiredDriftStrikes = 3;

    typedef LONG (NTAPI *PFN_NtQueryInformationProcess)(
        HANDLE ProcessHandle,
        ULONG ProcessInformationClass,
        PVOID ProcessInformation,
        ULONG ProcessInformationLength,
        PULONG ReturnLength);

    std::string ToLowerAscii(const char* szText)
    {
        std::string strOut;
        if (!szText)
            return strOut;
        for (; *szText; ++szText)
            strOut.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(*szText))));
        return strOut;
    }

    std::string TCharToLowerAscii(const TCHAR* szText)
    {
        if (!szText)
            return std::string();
#ifdef UNICODE
        char szBuf[MAX_PATH] = { 0 };
        if (::WideCharToMultiByte(CP_ACP, 0, szText, -1, szBuf, sizeof(szBuf), NULL, NULL) > 0)
        {
            szBuf[sizeof(szBuf) - 1] = '\0';
            return ToLowerAscii(szBuf);
        }
        return std::string();
#else
        return ToLowerAscii(szText);
#endif
    }

    std::string TCharToAscii(const TCHAR* szText)
    {
        if (!szText)
            return std::string();
#ifdef UNICODE
        char szBuf[MAX_PATH] = { 0 };
        if (::WideCharToMultiByte(CP_ACP, 0, szText, -1, szBuf, sizeof(szBuf), NULL, NULL) > 0)
        {
            szBuf[sizeof(szBuf) - 1] = '\0';
            return std::string(szBuf);
        }
        return std::string();
#else
        return std::string(szText);
#endif
    }

    bool MatchesBlacklistedProcess(const std::string& strLowerExe)
    {
        static const char* const kBlockedSubstrings[] = {
            "cheatengine",
            "cheat engine",
            "x64dbg",
            "x32dbg",
            "ollydbg",
            "wpepro",
            "wpe pro",
            "speedgear",
            "speed gear",
            "artmoney",
            "processhacker",
            "openkore"
        };

        for (size_t i = 0; i < sizeof(kBlockedSubstrings) / sizeof(kBlockedSubstrings[0]); ++i)
        {
            if (strLowerExe.find(kBlockedSubstrings[i]) != std::string::npos)
                return true;
        }

        if (strLowerExe == "rpe.exe")
            return true;

        return false;
    }

    bool IsBrowserWindowClass(const std::string& strLowerClass)
    {
        return (strLowerClass.find("chrome_widgetwin") != std::string::npos) ||
               (strLowerClass == "mozillawindowclass") ||
               (strLowerClass == "applicationframewindow") ||
               (strLowerClass == "ieframe");
    }

    bool MatchesBlacklistedWindow(const std::string& strLowerTitle, const std::string& strLowerClass)
    {
        // Avoid false positives on browser tabs/titles discussing tools.
        if (IsBrowserWindowClass(strLowerClass))
            return false;

        if (strLowerClass == "ollydbg")
            return true;

        if (strLowerClass == "qt5qwindowicon" &&
            (strLowerTitle.find("x64dbg") != std::string::npos ||
             strLowerTitle.find("x32dbg") != std::string::npos))
        {
            return true;
        }

        if (strLowerClass == "tapplication" &&
            (strLowerTitle.find("cheat engine") != std::string::npos ||
             strLowerTitle.find("speed gear") != std::string::npos ||
             strLowerTitle.find("artmoney") != std::string::npos))
        {
            return true;
        }

        if (strLowerClass.find("afx:") == 0 &&
            (strLowerTitle.find("wpe pro") != std::string::npos ||
             strLowerTitle.find("wpepro") != std::string::npos))
        {
            return true;
        }

        static const char* const kBlockedTitles[] = {
            "cheat engine",
            "cheatengine",
            "x64dbg",
            "x32dbg",
            "ollydbg",
            "wpe pro",
            "wpepro",
            "speed gear",
            "speedgear",
            "artmoney",
            "process hacker",
            "openkore",
            "ram packet editor"
        };

        for (size_t i = 0; i < sizeof(kBlockedTitles) / sizeof(kBlockedTitles[0]); ++i)
        {
            if (strLowerTitle.find(kBlockedTitles[i]) != std::string::npos)
                return true;
        }

        if (strLowerTitle == "rpe" ||
            strLowerTitle.find("rpe -") != std::string::npos ||
            strLowerTitle.find("rpe (") != std::string::npos)
        {
            return true;
        }

        return false;
    }

    struct SWindowScanContext
    {
        DWORD       dwSelfPid;
        bool        bDetected;
        std::string strMatch;
    };

    BOOL CALLBACK EnumGuardWindowsProc(HWND hwnd, LPARAM lParam)
    {
        SWindowScanContext* pCtx = reinterpret_cast<SWindowScanContext*>(lParam);
        if (!pCtx || pCtx->bDetected)
            return FALSE;

        if (!::IsWindowVisible(hwnd))
            return TRUE;

        DWORD dwPid = 0;
        ::GetWindowThreadProcessId(hwnd, &dwPid);
        if (dwPid == pCtx->dwSelfPid)
            return TRUE;

        char szTitle[256] = { 0 };
        if (::GetWindowTextA(hwnd, szTitle, sizeof(szTitle) - 1) <= 0)
            return TRUE;
        szTitle[sizeof(szTitle) - 1] = '\0';

        char szClass[128] = { 0 };
        ::GetClassNameA(hwnd, szClass, sizeof(szClass) - 1);
        szClass[sizeof(szClass) - 1] = '\0';

        const std::string strLowerTitle = ToLowerAscii(szTitle);
        const std::string strLowerClass = ToLowerAscii(szClass);
        if (MatchesBlacklistedWindow(strLowerTitle, strLowerClass))
        {
            pCtx->bDetected = true;
            pCtx->strMatch = szTitle;
            return FALSE;
        }

        return TRUE;
    }

    bool ScanProcesses(std::string& strOutMatch)
    {
        HANDLE hSnap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE)
            return false;

        PROCESSENTRY32 pe;
        ::ZeroMemory(&pe, sizeof(pe));
        pe.dwSize = sizeof(pe);

        bool bFound = false;
        const DWORD dwSelfPid = ::GetCurrentProcessId();
        if (::Process32First(hSnap, &pe))
        {
            do
            {
                if (pe.th32ProcessID == dwSelfPid)
                    continue;

                const std::string strLowerExe = TCharToLowerAscii(pe.szExeFile);
                if (MatchesBlacklistedProcess(strLowerExe))
                {
                    strOutMatch = TCharToAscii(pe.szExeFile);
                    bFound = true;
                    break;
                }
            } while (::Process32Next(hSnap, &pe));
        }

        ::CloseHandle(hSnap);
        return bFound;
    }

    bool DetectDebugger(std::string& strOutDetail, DWORD& dwOutExtra)
    {
        dwOutExtra = 0;

        if (::IsDebuggerPresent())
        {
            strOutDetail = "IsDebuggerPresent";
            dwOutExtra = 1;
            return true;
        }

        BOOL bRemoteDebugger = FALSE;
        if (::CheckRemoteDebuggerPresent(::GetCurrentProcess(), &bRemoteDebugger) && bRemoteDebugger)
        {
            strOutDetail = "CheckRemoteDebuggerPresent";
            dwOutExtra = 2;
            return true;
        }

        HMODULE hNtdll = ::GetModuleHandleA("ntdll.dll");
        if (hNtdll)
        {
            PFN_NtQueryInformationProcess pfnNtQueryInformationProcess =
                reinterpret_cast<PFN_NtQueryInformationProcess>(
                    ::GetProcAddress(hNtdll, "NtQueryInformationProcess"));
            if (pfnNtQueryInformationProcess)
            {
                const ULONG kProcessDebugPort = 7;
                DWORD_PTR dwDebugPort = 0;
                ULONG ulRetLen = 0;
                const LONG lStatus = pfnNtQueryInformationProcess(
                    ::GetCurrentProcess(),
                    kProcessDebugPort,
                    &dwDebugPort,
                    static_cast<ULONG>(sizeof(dwDebugPort)),
                    &ulRetLen);
                if (lStatus >= 0 && dwDebugPort != 0)
                {
                    strOutDetail = "NtQueryInformationProcess(ProcessDebugPort)";
                    dwOutExtra = 3;
                    return true;
                }
            }
        }

        CONTEXT ctx;
        ::ZeroMemory(&ctx, sizeof(ctx));
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (::GetThreadContext(::GetCurrentThread(), &ctx))
        {
            if (ctx.Dr0 != 0 || ctx.Dr1 != 0 || ctx.Dr2 != 0 || ctx.Dr3 != 0)
            {
                strOutDetail = "HardwareBreakpoint(Dr0-Dr3)";
                dwOutExtra = 4;
                return true;
            }
        }

        return false;
    }

    ULONGLONG GetWallClockMs()
    {
        FILETIME ft;
        ::GetSystemTimeAsFileTime(&ft);
        ULARGE_INTEGER uli;
        uli.LowPart = ft.dwLowDateTime;
        uli.HighPart = ft.dwHighDateTime;
        return uli.QuadPart / 10000ULL;
    }

    bool IsClientOnlineAndInGame(GLGaeaClient* pGaeaClient)
    {
        if (!pGaeaClient)
            return false;

        DxGlobalStage* pGlobalStage = pGaeaClient->GetGlobalStage();
        if (!pGlobalStage || pGlobalStage->IsEmulator())
            return false;

        CNetClient* pNetClient = pGlobalStage->GetNetClient();
        if (!pNetClient || !pNetClient->IsOnline())
            return false;

        return true;
    }
}

GLClientGuard& GLClientGuard::GetInstance()
{
    static GLClientGuard s_instance;
    return s_instance;
}

GLClientGuard::GLClientGuard()
    : m_fScanTimer(0.0f)
    , m_fSpeedCheckTimer(0.0f)
    , m_fAlertThrottleTimer(0.0f)
    , m_bClockInitialized(false)
    , m_bFileHashesSent(false)
    , m_bHashCached(false)
    , m_bSkillHashOk(false)
    , m_bItemHashOk(false)
    , m_bGlogicRccHashOk(false)
    , m_nSpeedDriftStrikes(0)
    , m_ullLastMonoMs(0)
    , m_ullLastWallMs(0)
    , m_dwSkillCrc(0)
    , m_dwItemCrc(0)
    , m_dwGlogicRccCrc(0)
{
    m_liLastQpc.QuadPart = 0;
    m_liQpcFreq.QuadPart = 0;
    ::SecureZeroMemory(m_szSkillHash, sizeof(m_szSkillHash));
    ::SecureZeroMemory(m_szItemHash, sizeof(m_szItemHash));
    ::SecureZeroMemory(m_szGlogicRccHash, sizeof(m_szGlogicRccHash));
    m_szSkillHash[0] = '0';
    m_szItemHash[0] = '0';
    m_szGlogicRccHash[0] = '0';
}

GLClientGuard::~GLClientGuard()
{
}

void GLClientGuard::Initialize(GLGaeaClient* pGaeaClient)
{
    (void)pGaeaClient;
    Reset();
}

void GLClientGuard::Reset()
{
    m_fScanTimer = 0.0f;
    m_fSpeedCheckTimer = 0.0f;
    m_fAlertThrottleTimer = 0.0f;
    m_bClockInitialized = false;
    m_bFileHashesSent = false;
    m_nSpeedDriftStrikes = 0;
    m_ullLastMonoMs = 0;
    m_ullLastWallMs = 0;
    m_liLastQpc.QuadPart = 0;
}

void GLClientGuard::OnEnterGame(GLGaeaClient* pGaeaClient)
{
    Reset();
    SendFileHashes(pGaeaClient);
}

void GLClientGuard::SendFileHashes(GLGaeaClient* pGaeaClient)
{
    if (m_bFileHashesSent)
        return;

    if (!GLClientGuardDetail::IsClientOnlineAndInGame(pGaeaClient))
        return;

    if (!m_bHashCached)
    {
        GLFileHash::SGLFileHashResult result;
        GLFileHash::ComputeFileHashes(result);

        m_bSkillHashOk = result.bSkillOk;
        m_bItemHashOk = result.bItemOk;
        m_bGlogicRccHashOk = result.bGlogicRccOk;

        ::StringCchCopyA(m_szSkillHash, sizeof(m_szSkillHash), result.szSkillHash);
        ::StringCchCopyA(m_szItemHash, sizeof(m_szItemHash), result.szItemHash);
        ::StringCchCopyA(m_szGlogicRccHash, sizeof(m_szGlogicRccHash), result.szGlogicRccHash);
        m_szSkillHash[sizeof(m_szSkillHash) - 1] = '\0';
        m_szItemHash[sizeof(m_szItemHash) - 1] = '\0';
        m_szGlogicRccHash[sizeof(m_szGlogicRccHash) - 1] = '\0';

        m_dwSkillCrc = result.dwSkillCrc;
        m_dwItemCrc = result.dwItemCrc;
        m_dwGlogicRccCrc = result.dwGlogicRccCrc;
        m_bHashCached = true;
    }

    GLMSG::SNETPC_CLIENT_FILE_HASH_CF msg;
    ::StringCchCopyA(msg.szSkillHash, sizeof(msg.szSkillHash), m_szSkillHash);
    ::StringCchCopyA(msg.szItemHash, sizeof(msg.szItemHash), m_szItemHash);
    ::StringCchCopyA(msg.szGlogicRccHash, sizeof(msg.szGlogicRccHash), m_szGlogicRccHash);
    msg.szSkillHash[sizeof(msg.szSkillHash) - 1] = '\0';
    msg.szItemHash[sizeof(msg.szItemHash) - 1] = '\0';
    msg.szGlogicRccHash[sizeof(msg.szGlogicRccHash) - 1] = '\0';
    msg.dwSkillCrc = m_dwSkillCrc;
    msg.dwItemCrc = m_dwItemCrc;
    msg.dwGlogicRccCrc = m_dwGlogicRccCrc;

    pGaeaClient->NETSENDTOFIELD(&msg);
    m_bFileHashesSent = true;
}

void GLClientGuard::ReportViolation(
    GLGaeaClient* pGaeaClient,
    BYTE byReason,
    float fDriftRatio,
    DWORD dwExtra,
    const char* szDetail)
{
    if (m_fAlertThrottleTimer > 0.0f)
        return;

    if (!GLClientGuardDetail::IsClientOnlineAndInGame(pGaeaClient))
        return;

    GLMSG::SNETPC_CLIENT_GUARD_ALERT_CF msg;
    msg.byReason = byReason;
    msg.fDriftRatio = fDriftRatio;
    msg.dwExtra = dwExtra;
    if (szDetail && szDetail[0])
    {
        ::StringCchCopyA(msg.szDetail, sizeof(msg.szDetail), szDetail);
        msg.szDetail[sizeof(msg.szDetail) - 1] = '\0';
    }

    pGaeaClient->NETSENDTOFIELD(&msg);
    m_fAlertThrottleTimer = GLClientGuardDetail::kAlertThrottleSec;
}

void GLClientGuard::ScanSystemAndDebugger(GLGaeaClient* pGaeaClient)
{
    std::string strDbgDetail;
    DWORD dwDbgExtra = 0;
    if (GLClientGuardDetail::DetectDebugger(strDbgDetail, dwDbgExtra))
    {
        ReportViolation(
            pGaeaClient,
            static_cast<BYTE>(GLMSG::EMGUARD_DEBUGGER),
            0.0f,
            dwDbgExtra,
            strDbgDetail.c_str());
        return;
    }

    std::string strProcMatch;
    if (GLClientGuardDetail::ScanProcesses(strProcMatch))
    {
        ReportViolation(
            pGaeaClient,
            static_cast<BYTE>(GLMSG::EMGUARD_PROCESS),
            0.0f,
            1,
            strProcMatch.c_str());
        return;
    }

    GLClientGuardDetail::SWindowScanContext wctx;
    wctx.dwSelfPid = ::GetCurrentProcessId();
    wctx.bDetected = false;
    ::EnumWindows(GLClientGuardDetail::EnumGuardWindowsProc, reinterpret_cast<LPARAM>(&wctx));
    if (wctx.bDetected)
    {
        ReportViolation(
            pGaeaClient,
            static_cast<BYTE>(GLMSG::EMGUARD_WINDOW),
            0.0f,
            2,
            wctx.strMatch.c_str());
        return;
    }
}

void GLClientGuard::CheckSpeedhackDrift(GLGaeaClient* pGaeaClient)
{
    const ULONGLONG ullNowMonoMs = ::GetTickCount64();
    const ULONGLONG ullNowWallMs = GLClientGuardDetail::GetWallClockMs();
    LARGE_INTEGER liNowQpc;
    liNowQpc.QuadPart = 0;
    ::QueryPerformanceCounter(&liNowQpc);

    if (!m_bClockInitialized)
    {
        ::QueryPerformanceFrequency(&m_liQpcFreq);
        m_ullLastMonoMs = ullNowMonoMs;
        m_ullLastWallMs = ullNowWallMs;
        m_liLastQpc = liNowQpc;
        m_bClockInitialized = true;
        return;
    }

    const ULONGLONG ullMonoElapsed = (ullNowMonoMs >= m_ullLastMonoMs) ? (ullNowMonoMs - m_ullLastMonoMs) : 0ULL;
    const ULONGLONG ullWallElapsed = (ullNowWallMs >= m_ullLastWallMs) ? (ullNowWallMs - m_ullLastWallMs) : 0ULL;
    const LONGLONG llQpcDelta = (liNowQpc.QuadPart >= m_liLastQpc.QuadPart) ? (liNowQpc.QuadPart - m_liLastQpc.QuadPart) : 0LL;

    m_ullLastMonoMs = ullNowMonoMs;
    m_ullLastWallMs = ullNowWallMs;
    m_liLastQpc = liNowQpc;

    if (ullWallElapsed < GLClientGuardDetail::kMinWallElapsedMs ||
        ullWallElapsed > GLClientGuardDetail::kMaxWallElapsedMs)
    {
        return;
    }

    const double dWallMs = static_cast<double>(ullWallElapsed);
    const double dTickRatio = static_cast<double>(ullMonoElapsed) / dWallMs;
    double dQpcRatio = dTickRatio;
    if (m_liQpcFreq.QuadPart > 0)
    {
        const double dQpcMs = (static_cast<double>(llQpcDelta) * 1000.0) / static_cast<double>(m_liQpcFreq.QuadPart);
        dQpcRatio = dQpcMs / dWallMs;
    }

    const bool bTickDrift = (ullMonoElapsed > 0ULL) &&
        (dTickRatio > GLClientGuardDetail::kMaxClockDriftRatio || dTickRatio < GLClientGuardDetail::kMinClockDriftRatio);
    const bool bQpcDrift = (llQpcDelta > 0LL) &&
        (dQpcRatio > GLClientGuardDetail::kMaxClockDriftRatio || dQpcRatio < GLClientGuardDetail::kMinClockDriftRatio);

    if (bTickDrift || bQpcDrift)
    {
        ++m_nSpeedDriftStrikes;
        if (m_nSpeedDriftStrikes >= GLClientGuardDetail::kRequiredDriftStrikes)
        {
            const double dReportRatio = bQpcDrift ? dQpcRatio : dTickRatio;
            char szDetail[64] = { 0 };
            _snprintf_s(
                szDetail,
                sizeof(szDetail),
                _TRUNCATE,
                "tick=%.3f qpc=%.3f wall=%I64u",
                dTickRatio,
                dQpcRatio,
                ullWallElapsed);
            ReportViolation(
                pGaeaClient,
                static_cast<BYTE>(GLMSG::EMGUARD_SPEEDHACK_DRIFT),
                static_cast<float>(dReportRatio),
                static_cast<DWORD>(m_nSpeedDriftStrikes),
                szDetail);
        }
    }
    else
    {
        m_nSpeedDriftStrikes = 0;
    }
}

void GLClientGuard::FrameMove(float fElapsedTime, GLGaeaClient* pGaeaClient)
{
    if (!GLClientGuardDetail::IsClientOnlineAndInGame(pGaeaClient))
        return;

    if (!m_bFileHashesSent)
        SendFileHashes(pGaeaClient);

    const float fSafeElapsed = (fElapsedTime > 0.0f && fElapsedTime < 10.0f) ? fElapsedTime : 0.0f;

    if (m_fAlertThrottleTimer > 0.0f)
    {
        m_fAlertThrottleTimer -= fSafeElapsed;
        if (m_fAlertThrottleTimer < 0.0f)
            m_fAlertThrottleTimer = 0.0f;
    }

    m_fScanTimer += fSafeElapsed;
    if (m_fScanTimer >= GLClientGuardDetail::kProcessDebuggerScanIntervalSec)
    {
        m_fScanTimer = 0.0f;
        ScanSystemAndDebugger(pGaeaClient);
    }

    m_fSpeedCheckTimer += fSafeElapsed;
    if (m_fSpeedCheckTimer >= GLClientGuardDetail::kSpeedhackCheckIntervalSec)
    {
        m_fSpeedCheckTimer = 0.0f;
        CheckSpeedhackDrift(pGaeaClient);
    }
}
