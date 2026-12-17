#pragma once

#include <string>

namespace sc
{
    class BaseStream;
}

namespace GLFileHash
{
    struct SGLFileHashResult
    {
        bool  bSkillOk;
        bool  bItemOk;
        bool  bGlogicRccOk;
        char  szSkillHash[65];
        char  szItemHash[65];
        char  szGlogicRccHash[65];
        DWORD dwSkillCrc;
        DWORD dwItemCrc;
        DWORD dwGlogicRccCrc;

        SGLFileHashResult();
        void Clear();
    };

    bool ComputeStreamHash(sc::BaseStream& stream, char szOutSha256[65], DWORD& dwOutCrc32);
    bool ComputeDiskFileHash(const std::string& strFilePath, char szOutSha256[65], DWORD& dwOutCrc32);
    bool ComputeGlogicFileHash(const std::string& strFileName, char szOutSha256[65], DWORD& dwOutCrc32);
    bool ComputeFileHashes(SGLFileHashResult& outResult);
}
