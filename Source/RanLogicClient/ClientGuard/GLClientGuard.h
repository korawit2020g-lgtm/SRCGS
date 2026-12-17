#pragma once

class GLGaeaClient;

class GLClientGuard
{
public:
    static GLClientGuard& GetInstance();

    void Initialize(GLGaeaClient* pGaeaClient);
    void Reset();
    void OnEnterGame(GLGaeaClient* pGaeaClient);
    void FrameMove(float fElapsedTime, GLGaeaClient* pGaeaClient);
    void SendFileHashes(GLGaeaClient* pGaeaClient);

private:
    GLClientGuard();
    ~GLClientGuard();
    GLClientGuard(const GLClientGuard&);
    GLClientGuard& operator=(const GLClientGuard&);

    void ScanSystemAndDebugger(GLGaeaClient* pGaeaClient);
    void CheckSpeedhackDrift(GLGaeaClient* pGaeaClient);
    void ReportViolation(
        GLGaeaClient* pGaeaClient,
        BYTE byReason,
        float fDriftRatio,
        DWORD dwExtra,
        const char* szDetail);

private:
    float         m_fScanTimer;
    float         m_fSpeedCheckTimer;
    float         m_fAlertThrottleTimer;
    bool          m_bClockInitialized;
    bool          m_bFileHashesSent;
    bool          m_bHashCached;
    bool          m_bSkillHashOk;
    bool          m_bItemHashOk;
    bool          m_bGlogicRccHashOk;
    int           m_nSpeedDriftStrikes;
    ULONGLONG     m_ullLastMonoMs;
    ULONGLONG     m_ullLastWallMs;
    LARGE_INTEGER m_liLastQpc;
    LARGE_INTEGER m_liQpcFreq;
    char          m_szSkillHash[65];
    char          m_szItemHash[65];
    char          m_szGlogicRccHash[65];
    DWORD         m_dwSkillCrc;
    DWORD         m_dwItemCrc;
    DWORD         m_dwGlogicRccCrc;
};
