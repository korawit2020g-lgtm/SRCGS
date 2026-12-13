#pragma once
#include "../s_NetGlobal.h"
#include "RebirthRules.h"
#include <windows.h>
#include <cstring>

namespace gsfeature {
enum { REBIRTH_PROTOCOL = 1, REBIRTH_QUOTE_CHANGED = 100 };
enum RebirthPhase { RebirthPreview = 0, RebirthCommit = 1 };
inline bool SameRebirthGuid(const GUID& a,const GUID& b) { return !std::memcmp(&a,&b,sizeof(GUID)); }
struct RebirthRequest : NET_MSG_GENERIC {
    ULONGLONG nonce;
    GUID card;
    DWORD version,phase,resetLevel,maxLevel,round;
    WORD x,y;
    RebirthRequest() : NET_MSG_GENERIC(NET_MSG_GS_REBIRTH_CA,sizeof(RebirthRequest)) {
        ZeroMemory(this,sizeof(RebirthRequest)); dwSize=sizeof(RebirthRequest);
        nType=NET_MSG_GS_REBIRTH_CA; version=REBIRTH_PROTOCOL;
    }
};
struct RebirthFeedback : NET_MSG_GENERIC {
    ULONGLONG nonce;
    GUID card;
    DWORD version,phase,result,resetLevel,maxLevel,round,limit,character;
    WORD x,y;
    RebirthFeedback() : NET_MSG_GENERIC(NET_MSG_GS_REBIRTH_FB,sizeof(RebirthFeedback)) {
        ZeroMemory(this,sizeof(RebirthFeedback)); dwSize=sizeof(RebirthFeedback);
        nType=NET_MSG_GS_REBIRTH_FB; version=REBIRTH_PROTOCOL; result=RebirthDisabled;
    }
};
enum RebirthClientPhase { RebirthIdle,RebirthWaiting,RebirthReady,RebirthSending };
struct RebirthClientQuote {
    RebirthFeedback data;
    ULONGLONG started;
    RebirthClientPhase state;
    RebirthClientQuote() : started(0),state(RebirthIdle) {}
    void Clear() { state=RebirthIdle; started=0; data=RebirthFeedback(); }
    bool Expired(ULONGLONG now) const {
        return state!=RebirthIdle && (now<started || now-started>=
            (state==RebirthReady?30000ULL:10000ULL));
    }
    void Begin(WORD x,WORD y,const GUID& card,DWORD character,ULONGLONG now) {
        // Process-wide serial survives character resets; stale responses cannot match a fresh request.
        static ULONGLONG serial=0;
        Clear(); data.nonce=++serial; if(!data.nonce) data.nonce=++serial;
        data.card=card; data.x=x; data.y=y; data.character=character;
        started=now; state=RebirthWaiting;
    }
    bool Matches(const RebirthFeedback& reply,ULONGLONG now) const {
        return !Expired(now) && state!=RebirthIdle && reply.nonce==data.nonce &&
            reply.version==REBIRTH_PROTOCOL && reply.character==data.character &&
            reply.x==data.x && reply.y==data.y && SameRebirthGuid(reply.card,data.card) &&
            reply.phase==static_cast<DWORD>(state==RebirthSending?RebirthCommit:RebirthPreview);
    }
    static bool ValidDisplay(const RebirthFeedback& reply) {
        return reply.result==RebirthOK && reply.resetLevel>=1 && reply.resetLevel<reply.maxLevel &&
            reply.maxLevel<=65535 && reply.limit==REBIRTH_LIMIT && reply.round<reply.limit;
    }
};
}
