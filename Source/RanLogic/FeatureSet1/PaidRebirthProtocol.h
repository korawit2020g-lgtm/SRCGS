#pragma once
#include "../s_NetGlobal.h"
#include "RebirthRules.h"
#include <windows.h>
#include <cstring>

namespace gsfeature {
enum { PAID_REBIRTH_PROTOCOL=1, PAID_REBIRTH_COST=50, PAID_REBIRTH_RESET_LEVEL=200 };
enum PaidRebirthPhase { PaidRebirthPreview=0, PaidRebirthCommit=1, PaidRebirthStatus=2 };
enum PaidRebirthResult {
    PaidRebirthOK=0, PaidRebirthDisabled=1, PaidRebirthBadSettings=2,
    PaidRebirthNotMaxLevel=3, PaidRebirthLimitReached=4, PaidRebirthUnsafeState=5,
    PaidRebirthPointOverflow=6, PaidRebirthInsufficientPremium=7,
    PaidRebirthWalletChanged=8, PaidRebirthQuoteChanged=9, PaidRebirthBusy=10,
    PaidRebirthDatabaseError=11, PaidRebirthIndeterminate=12
};
inline bool SamePaidRebirthGuid(const GUID& a,const GUID& b) {
    return std::memcmp(&a,&b,sizeof(GUID))==0;
}
inline bool ValidPaidRebirthGuid(const GUID& value) {
    const GUID zero={}; return !SamePaidRebirthGuid(value,zero);
}
inline PaidRebirthResult CheckPaidRebirth(bool enabled,unsigned level,unsigned maxLevel,
    unsigned resetLevel,unsigned round,bool safe,unsigned stats,unsigned skills,
    unsigned statsPerLevel,unsigned skillPerLevel) {
    if(resetLevel!=PAID_REBIRTH_RESET_LEVEL) return PaidRebirthBadSettings;
    switch(CheckRebirth(enabled,level,maxLevel,resetLevel,round,true,safe,
        stats,skills,statsPerLevel,skillPerLevel)) {
    case RebirthOK: return PaidRebirthOK;
    case RebirthDisabled: return PaidRebirthDisabled;
    case RebirthBadSettings: return PaidRebirthBadSettings;
    case RebirthNotMaxLevel: return PaidRebirthNotMaxLevel;
    case RebirthLimitReached: return PaidRebirthLimitReached;
    case RebirthUnsafeState: return PaidRebirthUnsafeState;
    case RebirthPointOverflow: return PaidRebirthPointOverflow;
    default: return PaidRebirthDatabaseError;
    }
}
struct PaidRebirthRequest : NET_MSG_GENERIC {
    ULONGLONG nonce;
    GUID operation;
    DWORD version,phase,resetLevel,maxLevel,round,cost;
    PaidRebirthRequest() : NET_MSG_GENERIC(NET_MSG_GS_PAID_REBIRTH_CF,sizeof(PaidRebirthRequest)) {
        ZeroMemory(this,sizeof(PaidRebirthRequest));dwSize=sizeof(PaidRebirthRequest);
        nType=NET_MSG_GS_PAID_REBIRTH_CF;version=PAID_REBIRTH_PROTOCOL;cost=PAID_REBIRTH_COST;
    }
};
struct PaidRebirthFeedback : NET_MSG_GENERIC {
    ULONGLONG nonce;
    GUID operation;
    DWORD version,phase,result,resetLevel,maxLevel,round,limit,cost,character;
    LONGLONG currentPremium,currentBattle;
    PaidRebirthFeedback() : NET_MSG_GENERIC(NET_MSG_GS_PAID_REBIRTH_FC,sizeof(PaidRebirthFeedback)) {
        ZeroMemory(this,sizeof(PaidRebirthFeedback));dwSize=sizeof(PaidRebirthFeedback);
        nType=NET_MSG_GS_PAID_REBIRTH_FC;version=PAID_REBIRTH_PROTOCOL;
        result=PaidRebirthDisabled;cost=PAID_REBIRTH_COST;limit=REBIRTH_LIMIT;
        currentPremium=-1;currentBattle=-1;
    }
};
enum PaidRebirthClientState {
    PaidRebirthIdle,PaidRebirthWaiting,PaidRebirthReady,PaidRebirthSending,PaidRebirthUncertain
};
struct PaidRebirthClientQuote {
    PaidRebirthFeedback data;
    PaidRebirthClientState state;
    ULONGLONG started,lastStatus;
    PaidRebirthClientQuote() : state(PaidRebirthIdle),started(0),lastStatus(0) {}
    void Clear() { data=PaidRebirthFeedback();state=PaidRebirthIdle;started=lastStatus=0; }
    bool Busy() const { return state!=PaidRebirthIdle; }
    bool Expired(ULONGLONG now) const {
        if(state==PaidRebirthIdle || state==PaidRebirthUncertain)return false;
        return now<started || now-started>=(state==PaidRebirthReady?30000ULL:10000ULL);
    }
    void Begin(DWORD character,ULONGLONG now) {
        static ULONGLONG serial=0;Clear();data.nonce=++serial;
        if(!data.nonce)data.nonce=++serial;
        data.character=character;started=now;state=PaidRebirthWaiting;
    }
    void MarkUncertain(ULONGLONG now) {
        if(state==PaidRebirthSending){state=PaidRebirthUncertain;started=now;lastStatus=0;}
    }
    bool CanPoll(ULONGLONG now) const {
        return state==PaidRebirthUncertain && (!lastStatus || now<lastStatus || now-lastStatus>=3000ULL);
    }
    void MarkStatusPoll(ULONGLONG now) {lastStatus=now;}
    bool Matches(const PaidRebirthFeedback& reply,ULONGLONG now) const {
        if(state==PaidRebirthIdle || reply.version!=PAID_REBIRTH_PROTOCOL ||
           reply.nonce!=data.nonce || reply.character!=data.character)return false;
        if(state==PaidRebirthWaiting)return !Expired(now) && reply.phase==PaidRebirthPreview;
        return (state==PaidRebirthSending || state==PaidRebirthUncertain) &&
            (reply.phase==PaidRebirthCommit || reply.phase==PaidRebirthStatus) &&
            ValidPaidRebirthGuid(data.operation) && SamePaidRebirthGuid(reply.operation,data.operation);
    }
    static bool ValidDisplay(const PaidRebirthFeedback& reply) {
        return reply.result==PaidRebirthOK && ValidPaidRebirthGuid(reply.operation) &&
            reply.resetLevel==PAID_REBIRTH_RESET_LEVEL && reply.maxLevel>reply.resetLevel &&
            reply.maxLevel<=65535 && reply.limit==REBIRTH_LIMIT && reply.round<reply.limit &&
            reply.cost==PAID_REBIRTH_COST && reply.currentPremium>=PAID_REBIRTH_COST && reply.currentBattle>=0;
    }
};
}
