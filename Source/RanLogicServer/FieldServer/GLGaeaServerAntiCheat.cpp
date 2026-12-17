#include "../pch.h"
#include <cstring>
#include <string>
#include "../../RanLogic/Msg/GLContrlPcMsg.h"
#include "../../RanLogic/Util/GLFileHash.h"
#include "../Util/SecurityAuditLog.h"
#include "./GLGaeaServer.h"

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

namespace GLGaeaServerAntiCheatDetail
{
    struct SServerReferenceHashes
    {
        GLFileHash::SGLFileHashResult result;
        bool bSkillValid;
        bool bItemValid;
        bool bGlogicRccValid;

        SServerReferenceHashes()
            : bSkillValid(false)
            , bItemValid(false)
            , bGlogicRccValid(false)
        {
        }
    };

    bool IsHashStringValid(bool bOk, const char szHash[65])
    {
        if (!bOk || !szHash || szHash[0] == '\0')
            return false;
        if (strcmp(szHash, "0") == 0)
            return false;
        return strlen(szHash) == 64;
    }

    SServerReferenceHashes& GetServerHashStorage()
    {
        static SServerReferenceHashes s_storage;
        return s_storage;
    }

    BOOL CALLBACK InitServerHashesOnce(PINIT_ONCE, PVOID, PVOID*)
    {
        SServerReferenceHashes& storage = GetServerHashStorage();
        GLFileHash::ComputeFileHashes(storage.result);

        storage.bSkillValid = IsHashStringValid(storage.result.bSkillOk, storage.result.szSkillHash);
        storage.bItemValid = IsHashStringValid(storage.result.bItemOk, storage.result.szItemHash);
        storage.bGlogicRccValid = IsHashStringValid(storage.result.bGlogicRccOk, storage.result.szGlogicRccHash);

        if (!storage.bSkillValid)
            sc::writeLogWarn(std::string("[AntiCheat] Server reference hash unavailable for skill.ssf; skipping mismatch check for skill.ssf."));
        if (!storage.bItemValid)
            sc::writeLogWarn(std::string("[AntiCheat] Server reference hash unavailable for item.isf; skipping mismatch check for item.isf."));
        if (!storage.bGlogicRccValid)
            sc::writeLogWarn(std::string("[AntiCheat] Server reference hash unavailable for glogic.rcc; skipping mismatch check for glogic.rcc."));

        return TRUE;
    }

    const SServerReferenceHashes& GetServerReferenceHashes()
    {
        static INIT_ONCE s_initOnce = INIT_ONCE_STATIC_INIT;
        ::InitOnceExecuteOnce(&s_initOnce, InitServerHashesOnce, NULL, NULL);
        return GetServerHashStorage();
    }

    void CopySafeAuditString(const char* pSrc, size_t nSrcBytes, char* pDst, size_t nDstBytes)
    {
        if (!pDst || nDstBytes == 0)
            return;

        memset(pDst, 0, nDstBytes);
        if (!pSrc || nSrcBytes == 0)
            return;

        const size_t nCopy = (nSrcBytes < nDstBytes) ? nSrcBytes : (nDstBytes - 1);
        for (size_t i = 0; i < nCopy; ++i)
        {
            const unsigned char ch = static_cast<unsigned char>(pSrc[i]);
            if (ch == '\0')
                break;
            pDst[i] = (ch < 0x20 || ch == 0x7F) ? ' ' : static_cast<char>(ch);
        }
        pDst[nDstBytes - 1] = '\0';
    }

    const char* ReasonToString(BYTE byReason)
    {
        switch (byReason)
        {
        case GLMSG::EMGUARD_PROCESS:         return "PROCESS";
        case GLMSG::EMGUARD_WINDOW:          return "WINDOW";
        case GLMSG::EMGUARD_DEBUGGER:        return "DEBUGGER";
        case GLMSG::EMGUARD_SPEEDHACK_DRIFT: return "SPEEDHACK_DRIFT";
        case GLMSG::EMGUARD_FILE_TAMPER:     return "FILE_TAMPER";
        default:                             return "UNKNOWN";
        }
    }

    BOOL KickAntiCheatClient(
        GLGaeaServer* pServer,
        GLChar* pChar,
        DWORD dwClientID)
    {
        if (!pServer)
            return FALSE;

        if (pChar)
        {
            NET_DISCONNECT_CHARACTER msgDisconnect;
            msgDisconnect.ChaDbNum = pChar->CharDbNum();
            pServer->SENDTOAGENT(&msgDisconnect);

            const DWORD dwCharSlot = pChar->ClientSlot();
            DxMsgServer* pMsgServer = pServer->GetMsgServer();
            if (pMsgServer && dwCharSlot != CLIENTID_NULL && dwCharSlot != pServer->GetAgentSlot())
            {
                pMsgServer->CloseClient(dwCharSlot, net::KICKOUT_ILLEGAL_MSG);
                if (dwClientID != dwCharSlot)
                    return FALSE;
                return TRUE;
            }

            pServer->ReserveDropOutPC(pChar->GetGaeaID(), db::DbActionNull::Null);
            return FALSE;
        }

        return FALSE;
    }
}

BOOL GLGaeaServer::MsgClientGuardAlertCF(DWORD dwClientID, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    if (!nmg || nmg->Size() != sizeof(GLMSG::SNETPC_CLIENT_GUARD_ALERT_CF) || dwGaeaID == GAEAID_NULL)
    {
        const std::string strIp = GetClientIP(dwClientID);
        SecurityAudit::LogAntiCheat(sc::string::format(
            "event=CLIENT_GUARD_INVALID_MSG server=Field slot=%1% ip=%2% gaeaId=%3% size=%4% action=AUTO_KICK",
            dwClientID,
            strIp.c_str(),
            dwGaeaID,
            nmg ? nmg->Size() : 0));
        return FALSE;
    }

    const GLMSG::SNETPC_CLIENT_GUARD_ALERT_CF* pPacket =
        static_cast<const GLMSG::SNETPC_CLIENT_GUARD_ALERT_CF*>(nmg);

    char szDetail[64];
    GLGaeaServerAntiCheatDetail::CopySafeAuditString(
        pPacket->szDetail, sizeof(pPacket->szDetail), szDetail, sizeof(szDetail));

    GLChar* pChar = GetChar(dwGaeaID);
    const DWORD dwChaDbNum = pChar ? pChar->CharDbNum() : 0;
    const char* szChaName = (pChar && pChar->GetName()[0]) ? pChar->GetName() : "<unknown>";
    const DWORD dwUserDbNum = pChar ? pChar->GetUserID() : 0;
    const DWORD dwUserLevel = pChar ? pChar->UserLevel() : 0;
    const DWORD dwAuditSlot = pChar ? pChar->ClientSlot() : dwClientID;
    const std::string strIp = GetClientIP(dwAuditSlot);
    const char* szReason = GLGaeaServerAntiCheatDetail::ReasonToString(pPacket->byReason);

    const bool bShouldKick = (!pChar) || (dwUserLevel < USER_GM3);
    const char* szAction = bShouldKick ? "AUTO_KICK" : "LOG_ONLY_GM";

    SecurityAudit::LogAntiCheat(sc::string::format(
        "event=CLIENT_GUARD_ALERT chaDbNum=%1% chaName=%2% userDbNum=%3% userLvl=%4% slot=%5% ip=%6% reason=%7% extra=%8% ratio=%9% detail=\"%10%\" action=%11%",
        dwChaDbNum,
        szChaName,
        dwUserDbNum,
        dwUserLevel,
        dwAuditSlot,
        strIp.c_str(),
        szReason,
        pPacket->dwExtra,
        pPacket->fDriftRatio,
        szDetail,
        szAction));

    if (bShouldKick)
    {
        return GLGaeaServerAntiCheatDetail::KickAntiCheatClient(this, pChar, dwClientID);
    }

    return TRUE;
}

BOOL GLGaeaServer::MsgClientFileHashCF(DWORD dwClientID, DWORD dwGaeaID, NET_MSG_GENERIC* nmg)
{
    if (!nmg || nmg->Size() != sizeof(GLMSG::SNETPC_CLIENT_FILE_HASH_CF) || dwGaeaID == GAEAID_NULL)
    {
        const std::string strIp = GetClientIP(dwClientID);
        SecurityAudit::LogAntiCheat(sc::string::format(
            "event=FILE_HASH_INVALID_MSG server=Field slot=%1% ip=%2% gaeaId=%3% size=%4% action=AUTO_KICK",
            dwClientID,
            strIp.c_str(),
            dwGaeaID,
            nmg ? nmg->Size() : 0));
        return FALSE;
    }

    const GLMSG::SNETPC_CLIENT_FILE_HASH_CF* pPacket =
        static_cast<const GLMSG::SNETPC_CLIENT_FILE_HASH_CF*>(nmg);

    char szClientSkillHash[65];
    char szClientItemHash[65];
    char szClientGlogicRccHash[65];
    GLGaeaServerAntiCheatDetail::CopySafeAuditString(
        pPacket->szSkillHash, sizeof(pPacket->szSkillHash), szClientSkillHash, sizeof(szClientSkillHash));
    GLGaeaServerAntiCheatDetail::CopySafeAuditString(
        pPacket->szItemHash, sizeof(pPacket->szItemHash), szClientItemHash, sizeof(szClientItemHash));
    GLGaeaServerAntiCheatDetail::CopySafeAuditString(
        pPacket->szGlogicRccHash, sizeof(pPacket->szGlogicRccHash), szClientGlogicRccHash, sizeof(szClientGlogicRccHash));

    const GLGaeaServerAntiCheatDetail::SServerReferenceHashes& ref =
        GLGaeaServerAntiCheatDetail::GetServerReferenceHashes();

    std::string strMismatches;
    if (ref.bSkillValid)
    {
        if (_stricmp(szClientSkillHash, ref.result.szSkillHash) != 0 ||
            pPacket->dwSkillCrc != ref.result.dwSkillCrc)
        {
            strMismatches.append(sc::string::format(
                "skill.ssf(cli=%1%/%2%,srv=%3%/%4%)",
                szClientSkillHash,
                pPacket->dwSkillCrc,
                ref.result.szSkillHash,
                ref.result.dwSkillCrc));
        }
    }

    if (ref.bItemValid)
    {
        if (_stricmp(szClientItemHash, ref.result.szItemHash) != 0 ||
            pPacket->dwItemCrc != ref.result.dwItemCrc)
        {
            if (!strMismatches.empty())
                strMismatches.append(";");
            strMismatches.append(sc::string::format(
                "item.isf(cli=%1%/%2%,srv=%3%/%4%)",
                szClientItemHash,
                pPacket->dwItemCrc,
                ref.result.szItemHash,
                ref.result.dwItemCrc));
        }
    }

    if (ref.bGlogicRccValid)
    {
        if (_stricmp(szClientGlogicRccHash, ref.result.szGlogicRccHash) != 0 ||
            pPacket->dwGlogicRccCrc != ref.result.dwGlogicRccCrc)
        {
            if (!strMismatches.empty())
                strMismatches.append(";");
            strMismatches.append(sc::string::format(
                "glogic.rcc(cli=%1%/%2%,srv=%3%/%4%)",
                szClientGlogicRccHash,
                pPacket->dwGlogicRccCrc,
                ref.result.szGlogicRccHash,
                ref.result.dwGlogicRccCrc));
        }
    }

    if (!strMismatches.empty())
    {
        GLChar* pChar = GetChar(dwGaeaID);
        const DWORD dwChaDbNum = pChar ? pChar->CharDbNum() : 0;
        const char* szChaName = (pChar && pChar->GetName()[0]) ? pChar->GetName() : "<unknown>";
        const DWORD dwUserDbNum = pChar ? pChar->GetUserID() : 0;
        const DWORD dwUserLevel = pChar ? pChar->UserLevel() : 0;
        const DWORD dwAuditSlot = pChar ? pChar->ClientSlot() : dwClientID;
        const std::string strIp = GetClientIP(dwAuditSlot);

        const bool bShouldKick = (!pChar) || (dwUserLevel < USER_GM3);
        const char* szAction = bShouldKick ? "AUTO_KICK" : "LOG_ONLY_GM";

        SecurityAudit::LogAntiCheat(sc::string::format(
            "event=FILE_HASH_MISMATCH chaDbNum=%1% chaName=%2% userDbNum=%3% userLvl=%4% slot=%5% ip=%6% detail=\"%7%\" action=%8%",
            dwChaDbNum,
            szChaName,
            dwUserDbNum,
            dwUserLevel,
            dwAuditSlot,
            strIp.c_str(),
            strMismatches.c_str(),
            szAction));

        if (bShouldKick)
        {
            return GLGaeaServerAntiCheatDetail::KickAntiCheatClient(this, pChar, dwClientID);
        }
    }

    return TRUE;
}
