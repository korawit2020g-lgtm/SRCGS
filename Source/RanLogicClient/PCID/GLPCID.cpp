#include "../pch.h"
#include <winsock2.h>
#include <iphlpapi.h>
#include <wincrypt.h>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../../RanLogic/s_NetGlobal.h"
#include "./GLPCID.h"

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

namespace GLPCIDDetail
{
    struct SLockState
    {
        CRITICAL_SECTION cs;

        SLockState()
        {
            ::InitializeCriticalSection(&cs);
        }

        ~SLockState()
        {
            ::DeleteCriticalSection(&cs);
        }
    };

    SLockState& GetLockStateStorage()
    {
        static SLockState s_lockState;
        return s_lockState;
    }

    BOOL CALLBACK InitLockOnceProc(PINIT_ONCE, PVOID, PVOID*)
    {
        GetLockStateStorage();
        return TRUE;
    }

    CRITICAL_SECTION* GetPcidLock()
    {
        static INIT_ONCE s_initOnce = INIT_ONCE_STATIC_INIT;
        ::InitOnceExecuteOnce(&s_initOnce, InitLockOnceProc, NULL, NULL);
        return &GetLockStateStorage().cs;
    }

    struct CScopedCriticalSection
    {
        CRITICAL_SECTION* m_pCs;

        explicit CScopedCriticalSection(CRITICAL_SECTION* pCs)
            : m_pCs(pCs)
        {
            if (m_pCs)
                ::EnterCriticalSection(m_pCs);
        }

        ~CScopedCriticalSection()
        {
            if (m_pCs)
                ::LeaveCriticalSection(m_pCs);
        }
    };

#pragma pack(push, 1)
    struct SRawSMBIOSData
    {
        BYTE  Used20CallingMethod;
        BYTE  SMBIOSMajorVersion;
        BYTE  SMBIOSMinorVersion;
        BYTE  DmiRevision;
        DWORD Length;
    };
#pragma pack(pop)

    std::string TrimAscii(const char* szInput)
    {
        if (!szInput)
            return std::string();

        const char* pBegin = szInput;
        while (*pBegin && std::isspace(static_cast<unsigned char>(*pBegin)))
            ++pBegin;

        const size_t len = std::strlen(pBegin);
        size_t end = len;
        while (end > 0 && std::isspace(static_cast<unsigned char>(pBegin[end - 1])))
            --end;

        return std::string(pBegin, end);
    }

    std::string ToLowerAscii(const std::string& strInput)
    {
        std::string strOut;
        strOut.reserve(strInput.size());
        for (size_t i = 0; i < strInput.size(); ++i)
            strOut.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(strInput[i]))));
        return strOut;
    }

    bool IsMeaningfulSmbiosValue(const std::string& strValue)
    {
        if (strValue.empty())
            return false;

        const std::string strLower = ToLowerAscii(strValue);
        static const char* const kPlaceholders[] = {
            "to be filled by o.e.m.",
            "default string",
            "none",
            "not specified",
            "not available",
            "n/a",
            "unknown",
            "system serial number",
            "system product name",
            "system manufacturer",
            "system version",
            "base board serial number",
            "chassis serial number",
            "00000000",
            "ffffffff",
            "123456789"
        };

        for (size_t i = 0; i < sizeof(kPlaceholders) / sizeof(kPlaceholders[0]); ++i)
        {
            if (strLower == kPlaceholders[i])
                return false;
        }

        return true;
    }

    std::string GetSmbiosString(const BYTE* pTable, size_t nStrStart, size_t nTableLen, BYTE byIndex)
    {
        if (!pTable || byIndex == 0 || nStrStart >= nTableLen)
            return std::string();

        size_t pos = nStrStart;
        for (BYTE current = 1; current < byIndex; ++current)
        {
            while (pos < nTableLen && pTable[pos] != 0)
                ++pos;
            if (pos >= nTableLen)
                return std::string();
            ++pos; // skip null terminator
        }

        if (pos >= nTableLen || pTable[pos] == 0)
            return std::string();

        size_t end = pos;
        while (end < nTableLen && pTable[end] != 0)
            ++end;

        if (end >= nTableLen)
            return std::string();

        return TrimAscii(reinterpret_cast<const char*>(pTable + pos));
    }

    void AppendFieldIfMeaningful(std::string& strOut, const char* szTag, const std::string& strVal)
    {
        if (!IsMeaningfulSmbiosValue(strVal))
            return;

        if (!strOut.empty())
            strOut.push_back('|');
        strOut.append(szTag);
        strOut.push_back('=');
        strOut.append(strVal);
    }

    std::string CollectSmbiosCanonicalString()
    {
        const DWORD dwSig = static_cast<DWORD>('RSMB');
        const DWORD dwSize = ::GetSystemFirmwareTable(dwSig, 0, NULL, 0);
        if (dwSize < sizeof(SRawSMBIOSData))
            return std::string();

        std::vector<BYTE> buffer(dwSize, 0);
        if (::GetSystemFirmwareTable(dwSig, 0, &buffer[0], dwSize) != dwSize)
            return std::string();

        const SRawSMBIOSData* pHeader = reinterpret_cast<const SRawSMBIOSData*>(&buffer[0]);
        if (pHeader->Length == 0 || pHeader->Length > dwSize - sizeof(SRawSMBIOSData))
            return std::string();

        const BYTE* pTable = &buffer[sizeof(SRawSMBIOSData)];
        const size_t nTableLen = static_cast<size_t>(pHeader->Length);

        std::string strBios;
        std::string strSys;
        std::string strBoard;

        size_t pos = 0;
        while (pos + 4 <= nTableLen)
        {
            const BYTE byType = pTable[pos];
            const BYTE byLength = pTable[pos + 1];
            if (byLength < 4 || pos + byLength > nTableLen)
                break;

            if (byType == 127)
                break;

            const size_t nStrStart = pos + byLength;

            if (byType == 0 && strBios.empty())
            {
                if (byLength > 0x04)
                    AppendFieldIfMeaningful(strBios, "BV", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x04]));
                if (byLength > 0x05)
                    AppendFieldIfMeaningful(strBios, "BVer", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x05]));
                if (byLength > 0x08)
                    AppendFieldIfMeaningful(strBios, "BD", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x08]));
            }
            else if (byType == 1 && strSys.empty())
            {
                if (byLength > 0x04)
                    AppendFieldIfMeaningful(strSys, "SM", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x04]));
                if (byLength > 0x05)
                    AppendFieldIfMeaningful(strSys, "SP", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x05]));
                if (byLength > 0x07)
                    AppendFieldIfMeaningful(strSys, "SS", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x07]));

                if (byLength >= 0x18)
                {
                    const BYTE* pUuid = pTable + pos + 0x08;
                    bool bAllZero = true;
                    bool bAllFF = true;
                    for (int i = 0; i < 16; ++i)
                    {
                        if (pUuid[i] != 0x00) bAllZero = false;
                        if (pUuid[i] != 0xFF) bAllFF = false;
                    }
                    if (!bAllZero && !bAllFF)
                    {
                        char szUuid[40] = { 0 };
                        _snprintf_s(
                            szUuid,
                            sizeof(szUuid),
                            _TRUNCATE,
                            "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
                            pUuid[0], pUuid[1], pUuid[2], pUuid[3],
                            pUuid[4], pUuid[5], pUuid[6], pUuid[7],
                            pUuid[8], pUuid[9], pUuid[10], pUuid[11],
                            pUuid[12], pUuid[13], pUuid[14], pUuid[15]);
                        AppendFieldIfMeaningful(strSys, "UUID", szUuid);
                    }
                }
            }
            else if (byType == 2 && strBoard.empty())
            {
                if (byLength > 0x04)
                    AppendFieldIfMeaningful(strBoard, "BM", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x04]));
                if (byLength > 0x05)
                    AppendFieldIfMeaningful(strBoard, "BP", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x05]));
                if (byLength > 0x07)
                    AppendFieldIfMeaningful(strBoard, "BS", GetSmbiosString(pTable, nStrStart, nTableLen, pTable[pos + 0x07]));
            }

            size_t nextPos = nStrStart;
            while (nextPos + 1 < nTableLen && !(pTable[nextPos] == 0 && pTable[nextPos + 1] == 0))
                ++nextPos;

            if (nextPos + 1 >= nTableLen)
                break;

            pos = nextPos + 2;
        }

        std::string strCombined;
        if (!strSys.empty())
            strCombined.append(strSys);
        if (!strBoard.empty())
        {
            if (!strCombined.empty()) strCombined.push_back('|');
            strCombined.append(strBoard);
        }
        if (!strBios.empty())
        {
            if (!strCombined.empty()) strCombined.push_back('|');
            strCombined.append(strBios);
        }

        return strCombined;
    }

    std::string CollectFallbackCanonicalString()
    {
        DWORD dwVolumeSerial = 0;
        ::GetVolumeInformationA("C:\\", NULL, 0, &dwVolumeSerial, NULL, NULL, NULL, 0);

        char szComputerName[MAX_COMPUTERNAME_LENGTH + 1] = { 0 };
        DWORD dwCompLen = sizeof(szComputerName);
        if (!::GetComputerNameA(szComputerName, &dwCompLen))
            szComputerName[0] = '\0';
        szComputerName[MAX_COMPUTERNAME_LENGTH] = '\0';

        char szOut[128] = { 0 };
        _snprintf_s(
            szOut,
            sizeof(szOut),
            _TRUNCATE,
            "VOL=%08lX|HOST=%s",
            static_cast<unsigned long>(dwVolumeSerial),
            szComputerName[0] ? szComputerName : "UNKNOWN");

        return std::string(szOut);
    }

    bool ComputeSha256Hex(const std::string& strInput, std::string& strOutHex)
    {
        strOutHex.clear();

        HCRYPTPROV hProv = NULL;
        HCRYPTHASH hHash = NULL;
        bool bSuccess = false;

        if (::CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        {
            if (::CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash))
            {
                const BYTE* pData = strInput.empty()
                    ? reinterpret_cast<const BYTE*>("")
                    : reinterpret_cast<const BYTE*>(strInput.data());
                if (::CryptHashData(hHash, pData, static_cast<DWORD>(strInput.size()), 0))
                {
                    BYTE digest[32] = { 0 };
                    DWORD dwLen = sizeof(digest);
                    if (::CryptGetHashParam(hHash, HP_HASHVAL, digest, &dwLen, 0) && dwLen == 32)
                    {
                        static const char s_hex[] = "0123456789abcdef";
                        strOutHex.reserve(64);
                        for (DWORD i = 0; i < 32; ++i)
                        {
                            strOutHex.push_back(s_hex[(digest[i] >> 4) & 0x0F]);
                            strOutHex.push_back(s_hex[digest[i] & 0x0F]);
                        }
                        bSuccess = true;
                    }
                }
                ::CryptDestroyHash(hHash);
            }
            ::CryptReleaseContext(hProv, 0);
        }

        if (bSuccess && strOutHex.size() > PCID_STRING_LENGTH)
            strOutHex.resize(PCID_STRING_LENGTH);

        return bSuccess;
    }

    std::string ComputeDeterministicFallbackHex(const std::string& strInput)
    {
        unsigned long long h1 = 14695981039346656037ULL;
        unsigned long long h2 = 1099511628211ULL;
        for (size_t i = 0; i < strInput.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(strInput[i]);
            h1 ^= c;
            h1 *= 1099511628211ULL;
            h2 ^= static_cast<unsigned long long>(c) + 0x9E3779B97F4A7C15ULL;
            h2 *= 14695981039346656037ULL;
        }
        char szBuf[33] = { 0 };
        _snprintf_s(szBuf, sizeof(szBuf), _TRUNCATE, "%016llx%016llx", h1, h2);
        return std::string(szBuf);
    }

    std::string HashToPcidHex(const std::string& strInput)
    {
        std::string strHex;
        if (ComputeSha256Hex(strInput, strHex) && !strHex.empty())
            return strHex;

        return ComputeDeterministicFallbackHex(strInput);
    }

    typedef ULONG (WINAPI *PFN_GetAdaptersAddresses)(
        ULONG Family,
        ULONG Flags,
        PVOID Reserved,
        PIP_ADAPTER_ADDRESSES AdapterAddresses,
        PULONG SizePointer);

    std::string CollectPrimaryMacRaw()
    {
        HMODULE hIphlpapi = ::LoadLibraryA("iphlpapi.dll");
        if (!hIphlpapi)
            return std::string();

        PFN_GetAdaptersAddresses pfnGetAdaptersAddresses =
            reinterpret_cast<PFN_GetAdaptersAddresses>(
                ::GetProcAddress(hIphlpapi, "GetAdaptersAddresses"));
        if (!pfnGetAdaptersAddresses)
        {
            ::FreeLibrary(hIphlpapi);
            return std::string();
        }

        ULONG ulBufLen = 16384;
        std::vector<BYTE> buffer(ulBufLen, 0);
        ULONG ulRet = pfnGetAdaptersAddresses(
            AF_UNSPEC,
            GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
            NULL,
            reinterpret_cast<PIP_ADAPTER_ADDRESSES>(&buffer[0]),
            &ulBufLen);

        if (ulRet == ERROR_BUFFER_OVERFLOW && ulBufLen > 0 && ulBufLen <= (4U * 1024U * 1024U))
        {
            buffer.assign(ulBufLen, 0);
            ulRet = pfnGetAdaptersAddresses(
                AF_UNSPEC,
                GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                NULL,
                reinterpret_cast<PIP_ADAPTER_ADDRESSES>(&buffer[0]),
                &ulBufLen);
        }

        std::string strActiveMac;
        std::string strAnyPhysicalMac;

        if (ulRet == NO_ERROR)
        {
            for (PIP_ADAPTER_ADDRESSES pCurr = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(&buffer[0]);
                 pCurr != NULL;
                 pCurr = pCurr->Next)
            {
                if (pCurr->IfType == IF_TYPE_SOFTWARE_LOOPBACK ||
                    pCurr->IfType == IF_TYPE_TUNNEL)
                {
                    continue;
                }

                if (pCurr->PhysicalAddressLength != 6)
                    continue;

                bool bAllZero = true;
                for (ULONG i = 0; i < 6; ++i)
                {
                    if (pCurr->PhysicalAddress[i] != 0)
                    {
                        bAllZero = false;
                        break;
                    }
                }
                if (bAllZero)
                    continue;

                char szMac[16] = { 0 };
                _snprintf_s(
                    szMac,
                    sizeof(szMac),
                    _TRUNCATE,
                    "%02X%02X%02X%02X%02X%02X",
                    pCurr->PhysicalAddress[0],
                    pCurr->PhysicalAddress[1],
                    pCurr->PhysicalAddress[2],
                    pCurr->PhysicalAddress[3],
                    pCurr->PhysicalAddress[4],
                    pCurr->PhysicalAddress[5]);

                if (pCurr->OperStatus == IfOperStatusUp)
                {
                    strActiveMac = szMac;
                    break;
                }

                if (strAnyPhysicalMac.empty())
                    strAnyPhysicalMac = szMac;
            }
        }

        ::FreeLibrary(hIphlpapi);
        return !strActiveMac.empty() ? strActiveMac : strAnyPhysicalMac;
    }
}

GLPCID& GLPCID::GetInstance()
{
    static GLPCID s_instance;
    return s_instance;
}

GLPCID::GLPCID()
    : m_bCollected(false)
{
}

GLPCID::~GLPCID()
{
}

void GLPCID::Collect()
{
    GLPCIDDetail::CScopedCriticalSection lock(GLPCIDDetail::GetPcidLock());
    if (m_bCollected && !m_strHWID.empty() && !m_strMAC.empty())
        return;

    std::string strHwidSource = GLPCIDDetail::CollectSmbiosCanonicalString();
    if (strHwidSource.empty())
        strHwidSource = GLPCIDDetail::CollectFallbackCanonicalString();

    m_strHWID = GLPCIDDetail::HashToPcidHex(strHwidSource);
    if (m_strHWID.size() > PCID_STRING_LENGTH)
        m_strHWID.resize(PCID_STRING_LENGTH);

    const std::string strRawMac = GLPCIDDetail::CollectPrimaryMacRaw();
    if (strRawMac.empty())
        m_strMAC = "000000000000";
    else
        m_strMAC = GLPCIDDetail::HashToPcidHex(strRawMac);

    if (m_strMAC.size() > PCID_STRING_LENGTH)
        m_strMAC.resize(PCID_STRING_LENGTH);

    m_bCollected = true;
}

const std::string& GLPCID::GetHWID()
{
    if (!m_bCollected)
        Collect();
    return m_strHWID;
}

const std::string& GLPCID::GetMAC()
{
    if (!m_bCollected)
        Collect();
    return m_strMAC;
}

void GLPCID::CopyTo(CHAR* szOutHWID, size_t cchHWID, CHAR* szOutMAC, size_t cchMAC)
{
    GLPCIDDetail::CScopedCriticalSection lock(GLPCIDDetail::GetPcidLock());
    if (!m_bCollected)
        Collect();

    if (szOutHWID && cchHWID > 0)
    {
        ::StringCchCopyA(szOutHWID, cchHWID, m_strHWID.c_str());
        szOutHWID[cchHWID - 1] = '\0';
    }

    if (szOutMAC && cchMAC > 0)
    {
        ::StringCchCopyA(szOutMAC, cchMAC, m_strMAC.c_str());
        szOutMAC[cchMAC - 1] = '\0';
    }
}
