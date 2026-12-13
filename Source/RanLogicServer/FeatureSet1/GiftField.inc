#include "../../RanLogic/FeatureSet1/FeatureMessages.h"
#include "../../RanLogic/FeatureSet1/GiftTransaction.h"
#include "../../RanLogic/FeatureSet1/GiftPoints.h"
#include "../Database/DbManager.h"
#include <limits>
#include <sstream>
#include "../Database/DBAction/DbAction.h"

namespace gsfeature {
// Execute in the existing single FIFO game-ADO queue, after older point saves.
// The field does not process a second point mutation until the atomic job finishes.
class GiftJob : public db::DbAction {
public:
    GiftTransaction tx; HANDLE finished; volatile LONG state; int result;
    GiftJob(const GiftTransaction& value):db::DbAction(db::GAME_DB),tx(value),
        finished(CreateEvent(NULL,TRUE,FALSE,NULL)),state(0),result(-1){}
    ~GiftJob(){if(finished)CloseHandle(finished);}
    int Execute(NetServer*) override {
        if(InterlockedCompareExchange(&state,1,0)==0){
            try{result=m_pDbManager->GsGiftTransaction(tx);}catch(...){result=-3;}
        }
        SetEvent(finished);return result;
    }
};
}

BOOL GLGaeaServer::MsgGsGiftAuthorized(DWORD slot, DWORD gaea, NET_MSG_GENERIC* packet)
{
    // Only the authenticated agent connection is dispatched with a null GaeaID.
    if (gaea != GAEAID_NULL || slot!=m_dwAgentSlot || !packet || packet->Size() != sizeof(gsfeature::BankAuthorized)) return FALSE;
    gsfeature::BankAuthorized* req = static_cast<gsfeature::BankAuthorized*>(packet);
    GLChar* sender = GetCharByDbNum(req->sender);
    if (!sender || req->version!=1 || !req->recipientUser || req->recipientUID[USR_ID_LENGTH]
        || !req->recipientUID[0] || req->count < 1 || req->count > gsfeature::CART_LIMIT
        || req->recipientName[CHR_ID_LENGTH] || req->operation[36] || strlen(req->operation) != 36) return FALSE;
    for (int i=0; i<36; ++i) {
        bool dash = i==8 || i==13 || i==18 || i==23;
        if (dash ? req->operation[i]!='-' : !isxdigit(static_cast<unsigned char>(req->operation[i]))) return FALSE;
    }
    gsfeature::GiftReply reply;
    strcpy_s(reply.operation,req->operation); strcpy_s(reply.recipientName,req->recipientName);
    reply.recipient=req->recipient;
    if(IsInstance()){
        reply.result=gsfeature::GIFT_INVALID; SENDTOCLIENT(sender->ClientSlot(),&reply); return TRUE;
    }
    gsfeature::GiftTransaction tx;
    tx.operation=req->operation; tx.sender=sender->CharDbNum(); tx.senderUser=sender->GetUserID();
    tx.senderName=sender->GetName(); tx.recipient=req->recipient; tx.recipientName=req->recipientName;
    tx.senderUID=sender->m_szUID;tx.recipientUser=req->recipientUser;tx.recipientUID=req->recipientUID;
    tx.count=req->count; tx.before=tx.after=sender->PointShopPointGet();
    __int64 premium=0, battle=0;
    std::ostringstream keys;
    for (WORD i=0;i<req->count;++i) {
        std::tr1::tuple<bool,__int64> price=m_pPointShop->Price(req->items[i]);
        std::tr1::tuple<bool,__int64> currency=m_pPointShop->Currency(req->items[i]);
        __int64 value=std::tr1::get<1>(price);
        // Zero is a valid test/free price. The catalog existence tuple and
        // currency still protect against items which are not offered for sale.
        if (!std::tr1::get<0>(price) || !std::tr1::get<0>(currency) || value<0 || value>=2147483647
            || (std::tr1::get<1>(currency)!=pointshop::POINT_SHOP_PREMIUM_POINT && std::tr1::get<1>(currency)!=pointshop::POINT_SHOP_BATTLE_POINT)
            || !GLogicData::GetInstance().GetItem(req->items[i])) {
            reply.result=gsfeature::GIFT_NOT_SELLING; SENDTOCLIENT(sender->ClientSlot(),&reply); return TRUE;
        }
        __int64& sum=(std::tr1::get<1>(currency)==pointshop::POINT_SHOP_PREMIUM_POINT)?premium:battle;
        if (!gsfeature::AddGiftCost(value,sum)) {
            reply.result=gsfeature::GIFT_NOT_SELLING; SENDTOCLIENT(sender->ClientSlot(),&reply); return TRUE;
        }
        keys << "<i m=\"" << req->items[i].Mid() << "\" s=\"" << req->items[i].Sid()
            << "\" p=\"" << value << "\" c=\"" << std::tr1::get<1>(currency) << "\"/>";
    }
    tx.itemKeys="<items>"+keys.str()+"</items>";
    gsfeature::GiftBalance after;
    if (!gsfeature::DebitGift(gsfeature::GiftBalance(tx.before.m_PointRefundable,tx.before.m_PointNotRefundable,tx.before.m_PointBattle),premium,battle,after)) {
        reply.result=gsfeature::GIFT_NO_POINTS; SENDTOCLIENT(sender->ClientSlot(),&reply); return TRUE;
    }
    tx.after.m_PointNotRefundable=after.nonRefundable;
    tx.after.m_PointRefundable=after.refundable; tx.after.m_PointBattle=after.battle;
    int result=-1;
    if(GetAdoMan()){
        std::tr1::shared_ptr<gsfeature::GiftJob> job(new gsfeature::GiftJob(tx));
        if(job->finished){
            AddGameAdoJob(job);
            DWORD waited=WaitForSingleObject(job->finished,500);
            if(waited==WAIT_TIMEOUT && InterlockedCompareExchange(&job->state,2,0)==0){
                // Cancel only a job which has NOT begun; never report a started commit as failed.
                result=-1;
            }else{
                WaitForSingleObject(job->finished,INFINITE);result=job->result;tx=job->tx;
            }
        }
    }
    if (result==1 || result==2 || result==3 || result==4) {
        if (result==1 || result==3 || result==4) {
            sender->PointShopPointSet(tx.after);
            NET_CHAR_POINT_CHANGE_CACHE_FH pointCache(tx.sender,tx.after);
            SENDTOCACHE(&pointCache);
            const __int64 logCost=premium>(std::numeric_limits<__int64>::max)()-battle
                ?(std::numeric_limits<__int64>::max)():premium+battle;
            if(result!=4)sender->PointShopPointLog(tx.before,tx.after,pointshop::BUY_ITEM,NATIVEID_NULL(),logCost);
        }
        reply.result=gsfeature::GIFT_OK;
        gsfeature::GiftCommitted notice; notice.sender=tx.sender; notice.recipient=tx.recipient;
        strcpy_s(notice.senderName,tx.senderName.c_str());
        // Bank entries are read from SHOP_DB on opening ItemBank, not mail cache.
        if(result!=4)SENDTOAGENT(&notice); // A known duplicate is not another gift.
    } else reply.result=result==-3?gsfeature::GIFT_UNKNOWN:gsfeature::GIFT_DATABASE_ERROR;
    SENDTOCLIENT(sender->ClientSlot(),&reply);
    if(result==-3){
        // Do not let an indeterminate debit be overwritten by subsequent in-memory point saves.
        GetMsgServer()->CloseClient(sender->ClientSlot(),net::UNDEFINE);
    }
    return TRUE;
}
