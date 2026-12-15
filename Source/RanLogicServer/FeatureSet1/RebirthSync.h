#pragma once
#include "../../RanLogic/FeatureSet1/RebirthProtocol.h"
#include "GsThaiAuditLog.h"
// Settings are read only by Server. Client hints are checked, never used as authority.
HRESULT GLChar::MsgGSRebirth(NET_MSG_GENERIC* message) {
    using namespace gsfeature;
    if(!message || message->nType!=NET_MSG_GS_REBIRTH_CA || message->Size()!=sizeof(RebirthRequest)) return E_FAIL;
    const RebirthRequest& request=*static_cast<RebirthRequest*>(message);
    if(request.version!=REBIRTH_PROTOCOL || !request.nonce || request.phase>RebirthCommit) return E_FAIL;
    const RebirthConfig& config=RebirthSettings();
    RebirthFeedback reply; reply.nonce=request.nonce; reply.phase=request.phase;
    reply.card=request.card; reply.x=request.x; reply.y=request.y; reply.character=GetCharID();
    reply.resetLevel=config.resetLevel; reply.maxLevel=GetMaxLevel();
    reply.round=m_wRebornNum; reply.limit=REBIRTH_LIMIT;
    SINVENITEM* card=m_cInventory.FindPosItem(request.x,request.y);
    const bool correct=card && IsRebirthCard(card->sItemCustom.GetNativeID().wMainID,
        card->sItemCustom.GetNativeID().wSubID) && card->sItemCustom.wTurnNum==1 &&
        SameRebirthGuid(card->sItemCustom.GetGuid(),request.card);
    GLLandMan* land=GetLandMan();
    const bool safe=IsValidBody() && land && land->IsPeaceZone() && !m_bInventoryLock &&
        !m_sCONFTING.IsFIGHTING() && !m_sTrade.Valid() && !IsPrivateMarketOpen();
    const bool extreme=(m_emClass & (GLCC_EXTREME_M|GLCC_EXTREME_W))!=0;
    reply.result=CheckRebirth(config.enabled,m_wLevel,GetMaxLevel(),config.resetLevel,m_wRebornNum,
        correct,safe,m_wStatsPoint,m_dwSkillPoint,
        extreme?GLCONST_CHAR::wLVL_2ndSTATS_P:GLCONST_CHAR::wLVL_STATS_P,
        extreme?GLCONST_CHAR::wLVL_2ndSKILL_P:GLCONST_CHAR::wLVL_SKILL_P);
    if(request.phase==RebirthCommit && reply.result==RebirthOK) {
        if(request.resetLevel!=reply.resetLevel || request.maxLevel!=reply.maxLevel || request.round!=reply.round)
            reply.result=REBIRTH_QUOTE_CHANGED;
        else if(FAILED(MsgReqRebirthCard(request.x,request.y))) reply.result=RebirthDatabaseError;
        // Return the committed revision, never the pre-commit quote.
        reply.round=m_wRebornNum;
        if(reply.result==RebirthOK) {
            char detailBuf[160];
            _snprintf_s(detailBuf, sizeof(detailBuf), _TRUNCATE, "%s %u | %s %u",
                gsthaiaudit::txt::LBL_REBIRTH_CARD(), static_cast<unsigned>(m_wRebornNum),
                gsthaiaudit::txt::LBL_LEVEL(), static_cast<unsigned>(m_wLevel));
            gsthaiaudit::Record(m_pGaeaServer, gsthaiaudit::txt::CAT_REBIRTH(), m_CharDbNum, m_szName,
                GetCurrentMap().getBaseMapID(), detailBuf);
        }
    }
    SendToClient(&reply);
    return reply.result==RebirthOK?S_OK:E_FAIL;
}
