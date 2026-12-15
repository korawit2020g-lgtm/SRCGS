#pragma once
#include "PaidRebirthSettings.h"
#include "../Database/DbManager.h"
#include "../../RanLogic/Msg/CharacterMsg.h"
#include "../Database/DBAction/DbAction.h"

namespace gsfeature {
// Uses the same single FIFO GAME_ADO executor as CharacterPointSet. Older absolute
// point saves finish first; the Field does not accept another mutation while waiting.
class PaidRebirthJob : public db::DbAction {
public:
    PaidRebirthTransaction tx;
    HANDLE finished;volatile LONG state;int result;
    explicit PaidRebirthJob(const PaidRebirthTransaction& value) : db::DbAction(db::GAME_DB),tx(value),
        finished(CreateEvent(NULL,TRUE,FALSE,NULL)),state(0),result(PaidRebirthDatabaseError) {}
    ~PaidRebirthJob() { if(finished)CloseHandle(finished); }
    int Execute(NetServer*) override {
        if(InterlockedCompareExchange(&state,1,0)==0) {
            try { result=m_pDbManager->GsPaidRebirthTransaction(tx); }
            catch(...) { result=tx.mode==PaidRebirthPreview?PaidRebirthDatabaseError:PaidRebirthIndeterminate; }
        }
        SetEvent(finished);return result;
    }
};
inline int RunPaidRebirthJob(GLGaeaServer* server,PaidRebirthTransaction& tx) {
    if(!server || server->IsInstance() || !server->GetAdoMan())return PaidRebirthDatabaseError;
    std::tr1::shared_ptr<PaidRebirthJob> job(new PaidRebirthJob(tx));
    if(!job->finished)return PaidRebirthDatabaseError;
    server->AddGameAdoJob(job);
    const DWORD wait=WaitForSingleObject(job->finished,500);
    if(wait==WAIT_TIMEOUT && InterlockedCompareExchange(&job->state,2,0)==0)
        return PaidRebirthBusy; // Never started; the worker will skip it later.
    if(WaitForSingleObject(job->finished,INFINITE)!=WAIT_OBJECT_0)
        return tx.mode==PaidRebirthPreview?PaidRebirthDatabaseError:PaidRebirthIndeterminate;
    tx=job->tx;return job->result;
}
inline bool ValidPaidWallet(const CHARACTER_POINT& point) {
    return point.Refundable()>=0 && point.Refundable()<=2147483647LL &&
        point.NotRefundable()>=0 && point.NotRefundable()<=2147483647LL &&
        point.Refundable()+point.NotRefundable()<=2147483647LL &&
        point.BattlePoint()>=0 && point.BattlePoint()<=2147483647LL;
}
}

HRESULT GLChar::MsgGSPaidRebirth(NET_MSG_GENERIC* message) {
    using namespace gsfeature;
    if(!message || message->nType!=NET_MSG_GS_PAID_REBIRTH_CF || message->Size()!=sizeof(PaidRebirthRequest))return E_FAIL;
    const PaidRebirthRequest& request=*static_cast<PaidRebirthRequest*>(message);
    if(request.version!=PAID_REBIRTH_PROTOCOL || !request.nonce || request.phase>PaidRebirthStatus)return E_FAIL;
    const PaidRebirthConfig& config=PaidRebirthSettings();
    PaidRebirthServerState& state=m_gsPaidRebirth;
    PaidRebirthFeedback reply;reply.nonce=request.nonce;reply.operation=request.operation;
    reply.phase=request.phase;reply.character=GetCharID();reply.resetLevel=config.resetLevel;
    reply.maxLevel=GetMaxLevel();reply.round=m_wRebornNum;
    const ULONGLONG now=GetTickCount64();
    if(state.uncertain) {
        reply.result=PaidRebirthIndeterminate;SendToClient(&reply);return E_FAIL;
    }
    if(request.phase!=PaidRebirthPreview && state.Matches(request) && state.completed) {
        reply=state.lastReply;reply.phase=request.phase;SendToClient(&reply);
        return reply.result==PaidRebirthOK?S_OK:E_FAIL;
    }
    if(request.phase==PaidRebirthStatus) {
        // The Field blocks while a started job runs. It can only observe a cached
        // terminal result or an uncommitted quote here; status never starts a charge.
        const bool uncommitted=state.Matches(request) && state.ready;
        reply.result=uncommitted?PaidRebirthQuoteChanged:PaidRebirthIndeterminate;
        if(uncommitted) {
            // A definitive no-charge status closes this quote. A delayed Commit
            // must receive the same terminal result, never start a fresh debit.
            state.ready=false;state.completed=true;state.lastReply=reply;
        }
        SendToClient(&reply);return E_FAIL;
    }
    if(request.cost!=PAID_REBIRTH_COST) {
        reply.result=PaidRebirthBadSettings;SendToClient(&reply);return E_FAIL;
    }
    const bool extreme=(m_emClass & (GLCC_EXTREME_M|GLCC_EXTREME_W))!=0;
    const unsigned statsPerLevel=extreme?GLCONST_CHAR::wLVL_2ndSTATS_P:GLCONST_CHAR::wLVL_STATS_P;
    const unsigned skillPerLevel=extreme?GLCONST_CHAR::wLVL_2ndSKILL_P:GLCONST_CHAR::wLVL_SKILL_P;
    GLLandMan* land=GetLandMan();
    const bool safe=!GetGaeaServer()->IsInstance() && IsValidBody() && land && land->IsPeaceZone() &&
        !m_bInventoryLock && !m_sCONFTING.IsFIGHTING() && !m_sTrade.Valid() && !IsPrivateMarketOpen();
    reply.result=CheckPaidRebirth(config.enabled,m_wLevel,GetMaxLevel(),config.resetLevel,m_wRebornNum,
        safe,m_wStatsPoint,m_dwSkillPoint,statsPerLevel,skillPerLevel);
    if(reply.result!=PaidRebirthOK) { SendToClient(&reply);return E_FAIL; }
    const ULONGLONG extra=static_cast<ULONGLONG>(GetMaxLevel()-config.resetLevel)*statsPerLevel;
    if(extra>4294967295ULL-m_dwRebirthExtraStats) {
        reply.result=PaidRebirthPointOverflow;SendToClient(&reply);return E_FAIL;
    }
    if(request.phase==PaidRebirthCommit && (!state.ready || !state.Matches(request) || state.Expired(now) ||
       state.quote.character!=GetCharID() || request.round!=m_wRebornNum ||
       request.maxLevel!=GetMaxLevel() || request.resetLevel!=config.resetLevel)) {
        reply.result=PaidRebirthQuoteChanged;SendToClient(&reply);return E_FAIL;
    }
    PaidRebirthTransaction tx;
    tx.user=GetUserID();tx.character=GetCharID();tx.round=m_wRebornNum;
    tx.maxLevel=GetMaxLevel();tx.resetLevel=config.resetLevel;tx.mode=request.phase;
    tx.dex=m_sStats.wDex;tx.intel=m_sStats.wInt;tx.strong=m_sStats.wStr;
    tx.power=m_sStats.wPow;tx.spirit=m_sStats.wSpi;tx.strength=m_sStats.wSta;
    tx.statsRemain=m_wStatsPoint;tx.skillPoint=m_dwSkillPoint;tx.statsPerLevel=statsPerLevel;
    if(request.phase==PaidRebirthPreview) {
        if(ValidPaidRebirthGuid(request.operation)) { reply.result=PaidRebirthQuoteChanged;SendToClient(&reply);return E_FAIL; }
        if(state.lastPreview && (now<state.lastPreview || now-state.lastPreview<1000ULL)) {
            reply.result=PaidRebirthBusy;SendToClient(&reply);return E_FAIL;
        }
        state.Clear();state.lastPreview=now;
        if(FAILED(CoCreateGuid(&tx.operation))) { reply.result=PaidRebirthDatabaseError;SendToClient(&reply);return E_FAIL; }
    } else {
        tx.operation=state.quote.operation;
        const CHARACTER_POINT point=PointShopPointGet();
        if(!ValidPaidWallet(point)) { reply.result=PaidRebirthWalletChanged;SendToClient(&reply);return E_FAIL; }
        tx.expectedPremium=point.Total();tx.expectedBattle=point.BattlePoint();
        state.ready=false;state.transaction=tx;
    }
    reply.operation=tx.operation;
    const int result=RunPaidRebirthJob(GetGaeaServer(),tx);
    reply.result=result;reply.currentPremium=tx.currentPremium;reply.currentBattle=tx.currentBattle;
    if(request.phase==PaidRebirthPreview) {
        if(result==PaidRebirthOK && tx.currentPremium<PAID_REBIRTH_COST)reply.result=PaidRebirthInsufficientPremium;
        if(reply.result==PaidRebirthOK) {
            const CHARACTER_POINT point(0,tx.currentPremium,tx.currentBattle);
            PointShopPointSet(point);
            state.quote=reply;state.created=GetTickCount64();state.ready=true;
        }
        SendToClient(&reply);return reply.result==PaidRebirthOK?S_OK:E_FAIL;
    }
    if(result==PaidRebirthOK) {
        // An exact SQL receipt is the only authority to apply the new revision.
        if(tx.committedRound!=m_wRebornNum+1 || tx.currentPremium<0 || tx.currentBattle<0)reply.result=PaidRebirthIndeterminate;
        else {
            m_wRebornNum=static_cast<WORD>(tx.committedRound);
            m_dwRebirthExtraStats+=static_cast<DWORD>(extra);
            m_wLevel=static_cast<WORD>(config.resetLevel);
            m_sExperience.lnNow=0;m_lnRestorableExp=0;m_lnLastSendExp=0;
            INIT_DATA(FALSE,FALSE,1.0f,false,false);
            m_sHP.TO_FULL();m_sMP.TO_FULL();m_sSP.TO_FULL();
            const CHARACTER_POINT point(0,tx.currentPremium,tx.currentBattle);
            PointShopPointSet(point);
            NET_CHAR_POINT_CHANGE_CACHE_FH cache(GetCharID(),point);SendToCache(&cache);
            GLMSG::SNETPC_REQ_LEVELUP_FB level;
            level.wLevel=m_wLevel;level.wStatsPoint=m_wStatsPoint;level.dwSkillPoint=m_dwSkillPoint;
            level.wGSRebirthRound=m_wRebornNum;level.bInitNowLevel=false;level.bJumping=true;level.bCalExp=false;
            level.sMapID=GetCurrentMap().getBaseMapID();SendToClient(&level);
            GLMSG::SNETPC_UPDATE_EXP exp;exp.lnNowExp=0;exp.bJumping=TRUE;SendToClient(&exp);
            GLMSG::SNETPC_REQ_LEVELUP_BRD view(m_wLevel);view.dwGaeaID=GetGaeaID();view.wGSRebirthRound=m_wRebornNum;
            SendMsgViewAround(&view);MsgSendUpdateState();
            state.applied=true;reply.round=m_wRebornNum;
            {
                char detailBuf[160];
                _snprintf_s(detailBuf, sizeof(detailBuf), _TRUNCATE, "%s %u | %s %u",
                    gsthaiaudit::txt::LBL_REBIRTH_PAID(), static_cast<unsigned>(m_wRebornNum),
                    gsthaiaudit::txt::LBL_LEVEL(), static_cast<unsigned>(m_wLevel));
                gsthaiaudit::Record(m_pGaeaServer, gsthaiaudit::txt::CAT_REBIRTH(), m_CharDbNum, m_szName,
                    GetCurrentMap().getBaseMapID(), detailBuf);
            }
        }
    } else if(result==PaidRebirthWalletChanged && tx.currentPremium>=0 && tx.currentBattle>=0) {
        PointShopPointSet(CHARACTER_POINT(0,tx.currentPremium,tx.currentBattle));
    }
    state.completed=true;state.lastReply=reply;
    state.uncertain=reply.result==PaidRebirthIndeterminate;
    SendToClient(&reply);
    if(state.uncertain) {
        sc::writeLogError(sc::string::format("[GS_PAID_REBIRTH] stage=indeterminate_close cha=%1% user=%2%",GetCharID(),GetUserID()));
        GetGaeaServer()->GetMsgServer()->CloseClient(ClientSlot(),net::UNDEFINE);
    }
    return reply.result==PaidRebirthOK?S_OK:E_FAIL;
}
