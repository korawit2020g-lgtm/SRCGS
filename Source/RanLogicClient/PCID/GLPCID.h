#pragma once

#include <string>

class GLPCID
{
public:
    static GLPCID& GetInstance();

    void Collect();
    bool IsCollected() const { return m_bCollected; }

    const std::string& GetHWID();
    const std::string& GetMAC();
    void CopyTo(CHAR* szOutHWID, size_t cchHWID, CHAR* szOutMAC, size_t cchMAC);

private:
    GLPCID();
    ~GLPCID();
    GLPCID(const GLPCID&);
    GLPCID& operator=(const GLPCID&);

private:
    bool        m_bCollected;
    std::string m_strHWID;
    std::string m_strMAC;
};
