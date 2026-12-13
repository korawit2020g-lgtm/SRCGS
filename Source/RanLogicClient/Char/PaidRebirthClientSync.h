#pragma once
// Included once by GLCharactorReq.cpp. Paid requests never consume an inventory card.
namespace {
void CopyPaidRebirthRequest(gsfeature::PaidRebirthRequest& request,
    const gsfeature::PaidRebirthFeedback& quote,gsfeature::PaidRebirthPhase phase) {
    request.nonce=quote.nonce;request.operation=quote.operation;request.phase=phase;
    request.resetLevel=quote.resetLevel;request.maxLevel=quote.maxLevel;
    request.round=quote.round;request.cost=quote.cost;
}
const wchar_t* PaidRebirthFailureText(DWORD result) {
    using namespace gsfeature;
    switch(result) {
    case PaidRebirthDisabled:return L"Server \u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e40\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a\u0e19\u0e35\u0e49";
    case PaidRebirthBadSettings:return L"\u0e15\u0e31\u0e49\u0e07\u0e04\u0e48\u0e32\u0e23\u0e30\u0e1a\u0e1a\u0e08\u0e38\u0e15\u0e34\u0e1a\u0e19 Server \u0e44\u0e21\u0e48\u0e16\u0e39\u0e01\u0e15\u0e49\u0e2d\u0e07";
    case PaidRebirthNotMaxLevel:return L"\u0e15\u0e49\u0e2d\u0e07\u0e21\u0e35\u0e40\u0e25\u0e40\u0e27\u0e25\u0e2a\u0e39\u0e07\u0e2a\u0e38\u0e14\u0e02\u0e2d\u0e07 Server \u0e01\u0e48\u0e2d\u0e19";
    case PaidRebirthLimitReached:return L"\u0e04\u0e23\u0e1a\u0e08\u0e33\u0e19\u0e27\u0e19\u0e08\u0e38\u0e15\u0e34\u0e17\u0e35\u0e48\u0e01\u0e33\u0e2b\u0e19\u0e14\u0e41\u0e25\u0e49\u0e27";
    case PaidRebirthUnsafeState:return L"\u0e2a\u0e16\u0e32\u0e19\u0e30\u0e2b\u0e23\u0e37\u0e2d\u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48\u0e1b\u0e31\u0e08\u0e08\u0e38\u0e1a\u0e31\u0e19\u0e44\u0e21\u0e48\u0e2d\u0e19\u0e38\u0e0d\u0e32\u0e15\u0e43\u0e2b\u0e49\u0e08\u0e38\u0e15\u0e34";
    case PaidRebirthPointOverflow:return L"\u0e41\u0e15\u0e49\u0e21\u0e2a\u0e40\u0e15\u0e15\u0e31\u0e2a\u0e2b\u0e23\u0e37\u0e2d\u0e2a\u0e01\u0e34\u0e25\u0e40\u0e01\u0e34\u0e19\u0e02\u0e35\u0e14\u0e08\u0e33\u0e01\u0e31\u0e14";
    case PaidRebirthInsufficientPremium:return L"\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e44\u0e21\u0e48\u0e1e\u0e2d \u0e15\u0e49\u0e2d\u0e07\u0e21\u0e35\u0e2d\u0e22\u0e48\u0e32\u0e07\u0e19\u0e49\u0e2d\u0e22 50 \u0e41\u0e15\u0e49\u0e21";
    case PaidRebirthWalletChanged:return L"\u0e22\u0e2d\u0e14\u0e41\u0e15\u0e49\u0e21\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e43\u0e2b\u0e21\u0e48";
    case PaidRebirthQuoteChanged:return L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e15\u0e31\u0e27\u0e25\u0e30\u0e04\u0e23\u0e40\u0e1b\u0e25\u0e35\u0e48\u0e22\u0e19\u0e41\u0e25\u0e49\u0e27 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e43\u0e2b\u0e21\u0e48";
    case PaidRebirthBusy:return L"Server \u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49\u0e40\u0e23\u0e34\u0e48\u0e21\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e08\u0e38\u0e15\u0e34 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14 Reborn \u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e43\u0e2b\u0e21\u0e48";
    case PaidRebirthDatabaseError:return L"\u0e22\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e1c\u0e25\u0e10\u0e32\u0e19\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49";
    default:return L"\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e17\u0e23\u0e32\u0e1a\u0e1c\u0e25\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23";
    }
}
bool ValidPaidRebirthCompletion(const gsfeature::PaidRebirthFeedback& reply,
    const gsfeature::PaidRebirthFeedback& quote) {
    using namespace gsfeature;
    return reply.result==PaidRebirthOK && reply.cost==PAID_REBIRTH_COST &&
        reply.resetLevel==PAID_REBIRTH_RESET_LEVEL && reply.maxLevel==quote.maxLevel &&
        reply.limit==REBIRTH_LIMIT && reply.round==quote.round+1 && reply.round<=REBIRTH_LIMIT &&
        reply.currentPremium>=0 && reply.currentBattle>=0;
}
}
bool GLCharacter::IsGSPaidRebirthBusy() const {
    return m_gsPaidRebirthQuote.Busy() || m_gsRebirthQuote.state!=gsfeature::RebirthIdle;
}
void GLCharacter::CancelGSPaidRebirth() {
    // Cancel only an unsent confirmation. A sent/uncertain payment stays locked.
    if(m_gsPaidRebirthQuote.state==gsfeature::PaidRebirthReady) m_gsPaidRebirthQuote.Clear();
}
void GLCharacter::UpdateGSPaidRebirthQuote() {
    using namespace gsfeature;
    const ULONGLONG now=GetTickCount64();
    if(m_gsPaidRebirthQuote.Busy() && m_gsPaidRebirthQuote.data.character!=GetCharID()) {
        m_gsPaidRebirthQuote.Clear();return;
    }
    if(m_gsPaidRebirthQuote.Expired(now)) {
        if(m_gsPaidRebirthQuote.state==PaidRebirthSending) {
            m_gsPaidRebirthQuote.MarkUncertain(now);
            m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e1c\u0e25\u0e08\u0e38\u0e15\u0e34\u0e08\u0e32\u0e01 Server \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d \u0e2b\u0e49\u0e32\u0e21\u0e01\u0e14\u0e08\u0e48\u0e32\u0e22\u0e0b\u0e49\u0e33 \u0e2b\u0e32\u0e01\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e17\u0e23\u0e32\u0e1a\u0e1c\u0e25\u0e43\u0e2b\u0e49\u0e2d\u0e2d\u0e01\u0e08\u0e32\u0e01\u0e40\u0e01\u0e21\u0e41\u0e25\u0e49\u0e27\u0e40\u0e02\u0e49\u0e32\u0e43\u0e2b\u0e21\u0e48\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e15\u0e23\u0e27\u0e08\u0e40\u0e25\u0e40\u0e27\u0e25\u0e41\u0e25\u0e30\u0e41\u0e15\u0e49\u0e21").c_str());
        } else {
            m_gsPaidRebirthQuote.Clear();
            m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e08\u0e38\u0e15\u0e34\u0e2b\u0e21\u0e14\u0e40\u0e27\u0e25\u0e32 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14 Reborn \u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e43\u0e2b\u0e21\u0e48 \u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49\u0e2a\u0e48\u0e07\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19").c_str());
        }
    }
    if(m_gsPaidRebirthQuote.CanPoll(now)) {
        PaidRebirthRequest request;
        CopyPaidRebirthRequest(request,m_gsPaidRebirthQuote.data,PaidRebirthStatus);
        m_gsPaidRebirthQuote.MarkStatusPoll(now);
        m_pGaeaClient->NETSENDTOFIELD(&request);
    }
}
HRESULT GLCharacter::RequestGSPaidRebirth(bool confirmed) {
    using namespace gsfeature;
    UpdateGSRebirthQuote();
    if(!confirmed) {
        if(IsGSPaidRebirthBusy()) {
            m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e21\u0e35\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e08\u0e38\u0e15\u0e34\u0e23\u0e2d\u0e2d\u0e22\u0e39\u0e48 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19 \u0e22\u0e01\u0e40\u0e25\u0e34\u0e01 \u0e2b\u0e23\u0e37\u0e2d\u0e23\u0e2d\u0e1c\u0e25\u0e23\u0e32\u0e22\u0e01\u0e32\u0e23\u0e40\u0e14\u0e34\u0e21\u0e01\u0e48\u0e2d\u0e19").c_str());
            return E_FAIL;
        }
        m_gsPaidRebirthQuote.Begin(GetCharID(),GetTickCount64());
        PaidRebirthRequest request;request.nonce=m_gsPaidRebirthQuote.data.nonce;
        m_pGaeaClient->NETSENDTOFIELD(&request);
        m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e08\u0e38\u0e15\u0e34\u0e41\u0e25\u0e30\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e08\u0e32\u0e01 Server...").c_str());
        return S_OK;
    }
    if(m_gsPaidRebirthQuote.state!=PaidRebirthReady) return E_FAIL;
    if(m_gsRebirthQuote.state!=RebirthIdle || m_gsPaidRebirthQuote.data.character!=GetCharID() ||
       !PaidRebirthClientQuote::ValidDisplay(m_gsPaidRebirthQuote.data)) {
        m_gsPaidRebirthQuote.Clear();return E_FAIL;
    }
    PaidRebirthRequest request;
    CopyPaidRebirthRequest(request,m_gsPaidRebirthQuote.data,PaidRebirthCommit);
    m_gsPaidRebirthQuote.state=PaidRebirthSending;
    m_gsPaidRebirthQuote.started=GetTickCount64();
    m_gsPaidRebirthQuote.lastStatus=0;
    m_pGaeaClient->NETSENDTOFIELD(&request);
    return S_OK;
}
void GLCharacter::MsgGSPaidRebirth(NET_MSG_GENERIC* message) {
    using namespace gsfeature;
    if(!message || message->nType!=NET_MSG_GS_PAID_REBIRTH_FC || message->Size()!=sizeof(PaidRebirthFeedback)) return;
    const PaidRebirthFeedback& reply=*static_cast<PaidRebirthFeedback*>(message);
    const ULONGLONG now=GetTickCount64();
    if(!m_gsPaidRebirthQuote.Matches(reply,now) || reply.character!=GetCharID()) return;
    if(reply.phase==PaidRebirthPreview) {
        if(reply.result!=PaidRebirthOK) {
            m_gsPaidRebirthQuote.Clear();
            const std::string text=sc::string::format(Thai(L"\u0e44\u0e21\u0e48\u0e2a\u0e32\u0e21\u0e32\u0e23\u0e16\u0e08\u0e38\u0e15\u0e34\u0e14\u0e49\u0e27\u0e22\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e44\u0e14\u0e49: %1% (Max Level: %2%, \u0e23\u0e2d\u0e1a %3%/%4%)"),Thai(PaidRebirthFailureText(reply.result)),reply.maxLevel,reply.round,reply.limit);
            m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,text.c_str());return;
        }
        if(!PaidRebirthClientQuote::ValidDisplay(reply)) {
            m_gsPaidRebirthQuote.Clear();
            m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e08\u0e38\u0e15\u0e34\u0e2b\u0e23\u0e37\u0e2d\u0e04\u0e48\u0e32\u0e1a\u0e23\u0e34\u0e01\u0e32\u0e23\u0e08\u0e32\u0e01 Server \u0e44\u0e21\u0e48\u0e16\u0e39\u0e01\u0e15\u0e49\u0e2d\u0e07 \u0e08\u0e36\u0e07\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e2a\u0e48\u0e07\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19").c_str());return;
        }
        m_gsPaidRebirthQuote.data=reply;m_gsPaidRebirthQuote.state=PaidRebirthReady;
        m_gsPaidRebirthQuote.started=now;
        const std::string text=sc::string::format(Thai(L"\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e08\u0e38\u0e15\u0e34\u0e14\u0e49\u0e27\u0e22\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19 %1% \u0e41\u0e15\u0e49\u0e21?\nLv.%2% \u0e01\u0e25\u0e31\u0e1a Lv.%3% / \u0e23\u0e2d\u0e1a\u0e15\u0e48\u0e2d\u0e44\u0e1b %4%/%5%\n\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e1b\u0e31\u0e08\u0e08\u0e38\u0e1a\u0e31\u0e19: %6% / \u0e04\u0e07\u0e40\u0e2b\u0e25\u0e37\u0e2d\u0e2b\u0e25\u0e31\u0e07\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08: %7%\n\u0e44\u0e21\u0e48\u0e43\u0e0a\u0e49\u0e1a\u0e31\u0e15\u0e23 \u0e41\u0e25\u0e30\u0e44\u0e21\u0e48\u0e2b\u0e31\u0e01\u0e41\u0e15\u0e49\u0e21\u0e0a\u0e19\u0e34\u0e14\u0e2d\u0e37\u0e48\u0e19\n\u0e40\u0e01\u0e47\u0e1a\u0e04\u0e48\u0e32\u0e2a\u0e40\u0e15\u0e15\u0e31\u0e2a\u0e41\u0e25\u0e30\u0e2a\u0e01\u0e34\u0e25\u0e40\u0e14\u0e34\u0e21 \u0e01\u0e14\u0e15\u0e01\u0e25\u0e07\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19"),reply.cost,reply.maxLevel,
            reply.resetLevel,reply.round+1,reply.limit,reply.currentPremium,reply.currentPremium-reply.cost);
        m_pGaeaClient->GetInterface()->DoModal(text.c_str(),UI::MODAL_QUESTION,UI::OKCANCEL,UI::MODAL_GS_PAID_REBIRTH);
        return;
    }
    if(reply.result==PaidRebirthOK && ValidPaidRebirthCompletion(reply,m_gsPaidRebirthQuote.data)) {
        // Native authoritative level and wallet packets apply the actual values.
        m_gsPaidRebirthQuote.Clear();
        const std::string text=sc::string::format(Thai(L"\u0e08\u0e38\u0e15\u0e34\u0e2a\u0e33\u0e40\u0e23\u0e47\u0e08 \u0e23\u0e2d\u0e1a %1%/%2% / \u0e04\u0e48\u0e32\u0e1a\u0e23\u0e34\u0e01\u0e32\u0e23\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19 %3% \u0e41\u0e15\u0e49\u0e21 / \u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e04\u0e07\u0e40\u0e2b\u0e25\u0e37\u0e2d %4%"),reply.round,reply.limit,reply.cost,reply.currentPremium);
        m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::LIGHTSKYBLUE,text.c_str());return;
    }
    if(reply.result==PaidRebirthOK ||
       reply.result==PaidRebirthDatabaseError || reply.result==PaidRebirthIndeterminate ||
       reply.result>PaidRebirthIndeterminate) {
        const bool notify=m_gsPaidRebirthQuote.state==PaidRebirthSending;
        m_gsPaidRebirthQuote.MarkUncertain(now);
        if(notify) m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e15\u0e23\u0e27\u0e08\u0e1c\u0e25\u0e08\u0e38\u0e15\u0e34\u0e08\u0e32\u0e01 Server \u0e01\u0e23\u0e38\u0e13\u0e32\u0e23\u0e2d \u0e2b\u0e49\u0e32\u0e21\u0e01\u0e14\u0e08\u0e48\u0e32\u0e22\u0e0b\u0e49\u0e33 \u0e2b\u0e32\u0e01\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e17\u0e23\u0e32\u0e1a\u0e1c\u0e25\u0e43\u0e2b\u0e49\u0e2d\u0e2d\u0e01\u0e08\u0e32\u0e01\u0e40\u0e01\u0e21\u0e41\u0e25\u0e49\u0e27\u0e40\u0e02\u0e49\u0e32\u0e43\u0e2b\u0e21\u0e48\u0e40\u0e1e\u0e37\u0e48\u0e2d\u0e15\u0e23\u0e27\u0e08\u0e40\u0e25\u0e40\u0e27\u0e25\u0e41\u0e25\u0e30\u0e41\u0e15\u0e49\u0e21").c_str());
        return;
    }
    m_gsPaidRebirthQuote.Clear();
    const std::string text=sc::string::format(Thai(L"\u0e44\u0e21\u0e48\u0e2a\u0e32\u0e21\u0e32\u0e23\u0e16\u0e08\u0e38\u0e15\u0e34\u0e14\u0e49\u0e27\u0e22\u0e41\u0e15\u0e49\u0e21\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19\u0e44\u0e14\u0e49: %1% (Max Level: %2%, \u0e23\u0e2d\u0e1a %3%/%4%)"),Thai(PaidRebirthFailureText(reply.result)),reply.maxLevel,reply.round,reply.limit);
    m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,text.c_str());
}
