#pragma once
#include "../../RanLogic/FeatureSet1/RebirthSettings.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../RanLogic/Msg/GLContrlServerMsg.h"
#include "../Database/DbManager.h"

namespace gsfeature {
inline void RebirthMessage(GLChar* player, const std::string& text) {
    GLMSG::SNET_SERVER_GENERALCHAT message;
    if (!message.SETTEXT(text)) return;
    msgpack::sbuffer buffer; msgpack::pack(buffer,message);
    player->SendToClient(NET_MSG_SERVER_GENERALCHAT,buffer);
}
}
inline HRESULT GLChar::MsgReqRebirthCard(WORD x, WORD y) {
    using namespace gsfeature;
    GLChar* player=this;
    const RebirthConfig& config=RebirthSettings();
    SINVENITEM* card=player->m_cInventory.FindPosItem(x,y);
    const bool extreme=(player->m_emClass & (GLCC_EXTREME_M|GLCC_EXTREME_W))!=0;
    const unsigned stats=extreme?GLCONST_CHAR::wLVL_2ndSTATS_P:GLCONST_CHAR::wLVL_STATS_P;
    const unsigned skills=extreme?GLCONST_CHAR::wLVL_2ndSKILL_P:GLCONST_CHAR::wLVL_SKILL_P;
    GLLandMan* land=player->GetLandMan();
    const bool safe=player->IsValidBody() && land && land->IsPeaceZone() &&
        !player->m_bInventoryLock && !player->m_sCONFTING.IsFIGHTING() &&
        !player->m_sTrade.Valid() && !player->IsPrivateMarketOpen();
    const bool correct=card && IsRebirthCard(card->sItemCustom.GetNativeID().wMainID,
        card->sItemCustom.GetNativeID().wSubID) && card->sItemCustom.wTurnNum==1;
    RebirthResult result=CheckRebirth(config.enabled,player->m_wLevel,player->GetMaxLevel(),
        config.resetLevel,player->m_wRebornNum,correct,safe,player->m_wStatsPoint,
        player->m_dwSkillPoint,stats,skills);
    if(result!=RebirthOK) {
        RebirthMessage(player,sc::string::format(Thai(L"\u0e08\u0e38\u0e15\u0e34\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08: code=%1% / Max Level=%2% / \u0e23\u0e2d\u0e1a=%3%/%4% (\u0e43\u0e0a\u0e49\u0e43\u0e19\u0e40\u0e02\u0e15\u0e1b\u0e25\u0e2d\u0e14\u0e20\u0e31\u0e22)"),result,player->GetMaxLevel(),player->m_wRebornNum,REBIRTH_LIMIT));
        return E_FAIL;
    }
    if(!player->SIMPLE_CHECK_ITEM(card->sItemCustom)) return E_FAIL;
    const unsigned oldLevel=player->m_wLevel,oldRound=player->m_wRebornNum;
    // Field has separate ODBC and ADO managers; only ADO implements the atomic rebirth transaction.
    db::IDbManager* database=player->GetGaeaServer()->GetAdoMan();
    sc::writeLogInfo(sc::string::format(
        "[GS_REBIRTH] stage=manager_select backend=ADO route=v2 available=%1% cha=%2%",
        database?1:0,player->CharDbNum()));
    if(!database || database->CommitRebirth(player,card,player->GetMaxLevel(),
        static_cast<WORD>(config.resetLevel))!=0) {
        RebirthMessage(player,Thai(L"\u0e08\u0e38\u0e15\u0e34\u0e44\u0e21\u0e48\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 (code=8): \u0e15\u0e23\u0e27\u0e08 log FieldServer [GS_REBIRTH] / SQL \u0e23\u0e38\u0e48\u0e19\u0e25\u0e48\u0e32\u0e2a\u0e38\u0e14"));
        sc::writeLogError(sc::string::format("[GS_REBIRTH] commit_failed cha=%1% expected_round=%2%",player->CharDbNum(),oldRound));
        return E_FAIL;
    }
    // SQL committed the card + level + revision atomically. Do not queue a second ItemDelete.
    player->m_wRebornNum=static_cast<WORD>(oldRound+1);
    player->m_dwRebirthExtraStats+=static_cast<DWORD>((player->GetMaxLevel()-config.resetLevel)*stats);
    if(!player->ConsumeInvenItem(x,y,false,1,true,false)) {
        sc::writeLogError("[GS_REBIRTH] critical runtime/card mismatch after commit; relog required");
        return E_FAIL;
    }
    player->m_wLevel=static_cast<WORD>(config.resetLevel);
    player->m_sExperience.lnNow=0; player->m_lnRestorableExp=0;
    player->m_lnLastSendExp=0;
    player->INIT_DATA(FALSE,FALSE,1.0f,false,false);
    player->m_sHP.TO_FULL(); player->m_sMP.TO_FULL(); player->m_sSP.TO_FULL();
    GLMSG::SNETPC_REQ_LEVELUP_FB level;
    level.wLevel=player->m_wLevel; level.wStatsPoint=player->m_wStatsPoint;
    level.wGSRebirthRound=player->m_wRebornNum;
    level.dwSkillPoint=player->m_dwSkillPoint; level.bInitNowLevel=false;
    level.bJumping=true; level.bCalExp=false; level.sMapID=player->GetCurrentMap().getBaseMapID();
    player->SendToClient(&level);
    GLMSG::SNETPC_UPDATE_EXP exp; exp.lnNowExp=0; exp.bJumping=TRUE; player->SendToClient(&exp);
    GLMSG::SNETPC_REQ_LEVELUP_BRD view(player->m_wLevel);
    view.dwGaeaID=player->GetGaeaID(); view.wGSRebirthRound=player->m_wRebornNum;
    player->SendMsgViewAround(&view);
    player->MsgSendUpdateState();
    RebirthMessage(player,sc::string::format(Thai(L"\u0e08\u0e38\u0e15\u0e34\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e23\u0e2d\u0e1a %1%/%4%: Lv.%2% -> Lv.%3% / \u0e40\u0e01\u0e47\u0e1a\u0e2a\u0e40\u0e15\u0e15\u0e31\u0e2a\u0e41\u0e25\u0e30\u0e2a\u0e01\u0e34\u0e25\u0e40\u0e14\u0e34\u0e21"),player->m_wRebornNum,oldLevel,player->m_wLevel,REBIRTH_LIMIT));
    sc::writeLogInfo(sc::string::format("[GS_REBIRTH] success cha=%1% round=%2% from=%3% to=%4%",player->CharDbNum(),player->m_wRebornNum,oldLevel,player->m_wLevel));
    return S_OK;
}
