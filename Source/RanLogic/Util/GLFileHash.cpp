#include "../pch.h"

#include <wincrypt.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include <boost/crc.hpp>

#include "../../SigmaCore/File/BaseStream.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../SigmaCore/String/StringFormat.h"
#include "../../EngineLib/G-Logic/GLogic.h"
#include "../GLogicDataMan.h"
#include "./GLFileHash.h"

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

namespace
{
    class CSha256CrcContext
    {
    public:
        CSha256CrcContext()
            : m_hProv(NULL)
            , m_hHash(NULL)
            , m_bValid(false)
        {
            if (::CryptAcquireContextA(&m_hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
            {
                if (::CryptCreateHash(m_hProv, CALG_SHA_256, 0, 0, &m_hHash))
                {
                    m_bValid = true;
                }
            }
        }

        ~CSha256CrcContext()
        {
            if (m_hHash)
            {
                ::CryptDestroyHash(m_hHash);
                m_hHash = NULL;
            }
            if (m_hProv)
            {
                ::CryptReleaseContext(m_hProv, 0);
                m_hProv = NULL;
            }
        }

        bool IsValid() const { return m_bValid; }

        bool Update(const BYTE* pData, DWORD dwBytes)
        {
            if (!m_bValid)
                return false;
            if (dwBytes == 0)
                return true;
            if (!::CryptHashData(m_hHash, pData, dwBytes, 0))
                return false;
            m_crc32.process_bytes(pData, static_cast<std::size_t>(dwBytes));
            return true;
        }

        bool Finalize(char szOutSha256[65], DWORD& dwOutCrc32)
        {
            if (!m_bValid)
                return false;

            BYTE digest[32] = { 0 };
            DWORD dwDigestLen = sizeof(digest);
            if (!::CryptGetHashParam(m_hHash, HP_HASHVAL, digest, &dwDigestLen, 0) || dwDigestLen != 32)
                return false;

            static const char s_hex[] = "0123456789abcdef";
            for (DWORD i = 0; i < 32; ++i)
            {
                szOutSha256[i * 2]     = s_hex[(digest[i] >> 4) & 0x0F];
                szOutSha256[i * 2 + 1] = s_hex[digest[i] & 0x0F];
            }
            szOutSha256[64] = '\0';
            dwOutCrc32 = static_cast<DWORD>(m_crc32.checksum());
            return true;
        }

    private:
        HCRYPTPROV         m_hProv;
        HCRYPTHASH         m_hHash;
        boost::crc_32_type m_crc32;
        bool               m_bValid;
    };

    void ResetHashOutput(char szOutSha256[65], DWORD& dwOutCrc32)
    {
        if (szOutSha256)
        {
            memset(szOutSha256, 0, 65);
            szOutSha256[0] = '0';
        }
        dwOutCrc32 = 0;
    }
}

namespace GLFileHash
{
    SGLFileHashResult::SGLFileHashResult()
    {
        Clear();
    }

    void SGLFileHashResult::Clear()
    {
        bSkillOk = false;
        bItemOk = false;
        bGlogicRccOk = false;
        memset(szSkillHash, 0, sizeof(szSkillHash));
        memset(szItemHash, 0, sizeof(szItemHash));
        memset(szGlogicRccHash, 0, sizeof(szGlogicRccHash));
        szSkillHash[0] = '0';
        szItemHash[0] = '0';
        szGlogicRccHash[0] = '0';
        dwSkillCrc = 0;
        dwItemCrc = 0;
        dwGlogicRccCrc = 0;
    }

    bool ComputeStreamHash(sc::BaseStream& stream, char szOutSha256[65], DWORD& dwOutCrc32)
    {
        ResetHashOutput(szOutSha256, dwOutCrc32);

        if (!stream.IsOpen())
            return false;

        const DWORD dwTotalSize = stream.GetFileSize();
        if (dwTotalSize == 0 || dwTotalSize == UINT_MAX)
            return false;

        const DWORD dwDefaultOffset = stream.GetDefaltOffSet();
        if (!stream.SetOffSet(-static_cast<long>(dwDefaultOffset)))
            return false;

        CSha256CrcContext ctx;
        if (!ctx.IsValid())
            return false;

        const DWORD kChunkSize = 65536;
        std::vector<BYTE> buffer(kChunkSize);
        DWORD dwRemaining = dwTotalSize;
        while (dwRemaining > 0)
        {
            const DWORD dwToRead = (dwRemaining > kChunkSize) ? kChunkSize : dwRemaining;
            if (!stream.ReadBuffer(&buffer[0], dwToRead))
                return false;
            if (!ctx.Update(&buffer[0], dwToRead))
                return false;
            dwRemaining -= dwToRead;
        }

        return ctx.Finalize(szOutSha256, dwOutCrc32);
    }

    bool ComputeDiskFileHash(const std::string& strFilePath, char szOutSha256[65], DWORD& dwOutCrc32)
    {
        ResetHashOutput(szOutSha256, dwOutCrc32);

        if (strFilePath.empty())
            return false;

        FILE* fp = NULL;
        if (fopen_s(&fp, strFilePath.c_str(), "rb") != 0 || !fp)
            return false;

        CSha256CrcContext ctx;
        if (!ctx.IsValid())
        {
            fclose(fp);
            return false;
        }

        const size_t kChunkSize = 65536;
        std::vector<BYTE> buffer(kChunkSize);
        bool bOk = true;
        size_t nRead = 0;
        while ((nRead = fread(&buffer[0], 1, kChunkSize, fp)) > 0)
        {
            if (!ctx.Update(&buffer[0], static_cast<DWORD>(nRead)))
            {
                bOk = false;
                break;
            }
        }

        if (ferror(fp))
            bOk = false;

        fclose(fp);

        if (!bOk)
            return false;

        return ctx.Finalize(szOutSha256, dwOutCrc32);
    }

    bool ComputeGlogicFileHash(const std::string& strFileName, char szOutSha256[65], DWORD& dwOutCrc32)
    {
        ResetHashOutput(szOutSha256, dwOutCrc32);

        if (strFileName.empty())
            return false;

        std::string strFullPath(GLOGIC::GetPath());
        strFullPath.append(strFileName);

        std::auto_ptr<sc::BaseStream> pBStream(
            GLOGIC::openfile_basestream(
                GLOGIC::UseLogicZipFile(),
                GLogicData::GetInstance().GetGlogicZipFile(),
                strFullPath.c_str(),
                strFileName,
                EMBYTECRYPT_NONE,
                GLOGIC::UseLogicPackFile()));

        if (!pBStream.get())
            return false;

        return ComputeStreamHash(*pBStream, szOutSha256, dwOutCrc32);
    }

    bool ComputeFileHashes(SGLFileHashResult& outResult)
    {
        outResult.Clear();

        GLogicData& glogic = GLogicData::GetInstance();

        const std::string strSkillFile = glogic.GetSkillFileName();
        if (!strSkillFile.empty())
            outResult.bSkillOk = ComputeGlogicFileHash(strSkillFile, outResult.szSkillHash, outResult.dwSkillCrc);

        const std::string strItemFile = glogic.GetItemFileName();
        if (!strItemFile.empty())
            outResult.bItemOk = ComputeGlogicFileHash(strItemFile, outResult.szItemHash, outResult.dwItemCrc);

        std::string strRccPath = glogic.GetGlogicZipFile();
        if (strRccPath.empty() || ::GetFileAttributesA(strRccPath.c_str()) == INVALID_FILE_ATTRIBUTES)
        {
            std::string strFallback(GLOGIC::GetPath());
            strFallback.append("GLogic.rcc");
            if (::GetFileAttributesA(strFallback.c_str()) != INVALID_FILE_ATTRIBUTES)
                strRccPath = strFallback;
        }
        if (!strRccPath.empty())
        {
            const DWORD dwAttr = ::GetFileAttributesA(strRccPath.c_str());
            if (dwAttr != INVALID_FILE_ATTRIBUTES && !(dwAttr & FILE_ATTRIBUTE_DIRECTORY))
                outResult.bGlogicRccOk = ComputeDiskFileHash(strRccPath, outResult.szGlogicRccHash, outResult.dwGlogicRccCrc);
        }

        return outResult.bSkillOk || outResult.bItemOk || outResult.bGlogicRccOk;
    }
}
