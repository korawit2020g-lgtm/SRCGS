#pragma once
// Included once by GLCharactorReq.cpp. No Client INI or local reset-level fallback.
void GLCharacter::UpdateGSRebirthQuote() {
    UpdateGSPaidRebirthQuote();
    if(!m_gsRebirthQuote.Expired(GetTickCount64())) return;
    const bool unknown=m_gsRebirthQuote.state==gsfeature::RebirthSending;
    m_gsRebirthQuote.Clear();
    m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,gsfeature::Thai(unknown?
        L"\u0e22\u0e31\u0e07\u0e44\u0e21\u0e48\u0e17\u0e23\u0e32\u0e1a\u0e1c\u0e25\u0e08\u0e38\u0e15\u0e34 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e15\u0e23\u0e27\u0e08\u0e40\u0e25\u0e40\u0e27\u0e25/\u0e1a\u0e31\u0e15\u0e23 \u0e2b\u0e23\u0e37\u0e2d\u0e2d\u0e2d\u0e01\u0e40\u0e02\u0e49\u0e32\u0e40\u0e01\u0e21\u0e43\u0e2b\u0e21\u0e48":
        L"\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e08\u0e38\u0e15\u0e34\u0e08\u0e32\u0e01 Server \u0e2b\u0e21\u0e14\u0e40\u0e27\u0e25\u0e32 \u0e01\u0e23\u0e38\u0e13\u0e32\u0e01\u0e14\u0e43\u0e0a\u0e49\u0e1a\u0e31\u0e15\u0e23\u0e2d\u0e35\u0e01\u0e04\u0e23\u0e31\u0e49\u0e07").c_str());
}
void GLCharacter::CancelGSRebirthQuote() {
    if(m_gsRebirthQuote.state==gsfeature::RebirthReady) m_gsRebirthQuote.Clear();
}
HRESULT GLCharacter::RequestGSRebirth(WORD x,WORD y,bool confirmed) {
    using namespace gsfeature;
    UpdateGSRebirthQuote();
    if(m_gsPaidRebirthQuote.Busy()) return E_FAIL;
    SINVENITEM* card=m_cInventory.FindPosItem(x,y);
    if(!card || !IsRebirthCard(card->sItemCustom.GetNativeID().wMainID,card->sItemCustom.GetNativeID().wSubID)) return E_FAIL;
    if(!confirmed) {
        if(m_gsRebirthQuote.state==RebirthWaiting || m_gsRebirthQuote.state==RebirthSending) return E_FAIL;
        m_gsRebirthQuote.Begin(x,y,card->sItemCustom.GetGuid(),GetCharID(),GetTickCount64());
        m_wInvenPosX1=x; m_wInvenPosY1=y; m_gsRebirthConfirmGuid=card->sItemCustom.GetGuid();
        RebirthRequest request; request.nonce=m_gsRebirthQuote.data.nonce;
        request.x=x; request.y=y; request.card=card->sItemCustom.GetGuid();
        m_pGaeaClient->NETSENDTOFIELD(&request);
        m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,Thai(L"\u0e01\u0e33\u0e25\u0e31\u0e07\u0e02\u0e2d\u0e02\u0e49\u0e2d\u0e21\u0e39\u0e25\u0e08\u0e38\u0e15\u0e34\u0e08\u0e32\u0e01 Server...").c_str());
        return S_OK;
    }
    const RebirthFeedback& quote=m_gsRebirthQuote.data;
    if(m_gsRebirthQuote.state!=RebirthReady) return E_FAIL;
    if(quote.character!=GetCharID() ||
       quote.x!=x || quote.y!=y || !SameRebirthGuid(quote.card,card->sItemCustom.GetGuid())) {
        m_gsRebirthQuote.Clear(); return E_FAIL;
    }
    RebirthRequest request; request.nonce=quote.nonce; request.phase=RebirthCommit;
    request.x=x; request.y=y; request.card=quote.card;
    request.resetLevel=quote.resetLevel; request.maxLevel=quote.maxLevel; request.round=quote.round;
    m_gsRebirthQuote.state=RebirthSending; m_gsRebirthQuote.started=GetTickCount64();
    m_pGaeaClient->NETSENDTOFIELD(&request);
    return S_OK;
}
void GLCharacter::MsgGSRebirth(NET_MSG_GENERIC* message) {
    using namespace gsfeature;
    if(!message || message->nType!=NET_MSG_GS_REBIRTH_FB || message->Size()!=sizeof(RebirthFeedback)) return;
    const RebirthFeedback& reply=*static_cast<RebirthFeedback*>(message);
    if(!m_gsRebirthQuote.Matches(reply,GetTickCount64()) || reply.character!=GetCharID()) return;
    if(reply.result!=RebirthOK || (reply.phase==RebirthPreview && !RebirthClientQuote::ValidDisplay(reply))) {
        m_gsRebirthQuote.Clear();
        const std::string text=sc::string::format(Thai(L"\u0e08\u0e38\u0e15\u0e34\u0e44\u0e21\u0e48\u0e44\u0e14\u0e49: code=%1% / Max Level=%2% / \u0e23\u0e2d\u0e1a=%3%/%4%\n\u0e15\u0e23\u0e27\u0e08\u0e01\u0e32\u0e23\u0e40\u0e1b\u0e34\u0e14\u0e23\u0e30\u0e1a\u0e1a \u0e40\u0e25\u0e40\u0e27\u0e25 \u0e40\u0e02\u0e15\u0e1b\u0e25\u0e2d\u0e14\u0e20\u0e31\u0e22 \u0e2b\u0e23\u0e37\u0e2d\u0e01\u0e14\u0e43\u0e0a\u0e49\u0e1a\u0e31\u0e15\u0e23\u0e43\u0e2b\u0e21\u0e48"),reply.result,reply.maxLevel,reply.round,reply.limit);
        m_pGaeaClient->PrintMsgText(NS_UITEXTCOLOR::DISABLE,text.c_str()); return;
    }
    if(reply.phase==RebirthCommit) {
        if(reply.round<=REBIRTH_LIMIT)m_wRebornNum=static_cast<WORD>(reply.round);
        m_gsRebirthQuote.Clear(); return;
    }
    if(m_gsRebirthQuote.state!=RebirthWaiting) return; // No duplicate or late modal.
    SINVENITEM* card=m_cInventory.FindPosItem(reply.x,reply.y);
    if(!card || !IsRebirthCard(card->sItemCustom.GetNativeID().wMainID,card->sItemCustom.GetNativeID().wSubID) ||
       !SameRebirthGuid(reply.card,card->sItemCustom.GetGuid())) { m_gsRebirthQuote.Clear(); return; }
    m_gsRebirthQuote.data=reply; m_gsRebirthQuote.state=RebirthReady;
    const std::string text=sc::string::format(Thai(L"\u0e22\u0e37\u0e19\u0e22\u0e31\u0e19\u0e08\u0e38\u0e15\u0e34\u0e01\u0e25\u0e31\u0e1a Lv.%1%?\nMax Level: %2% / \u0e23\u0e2d\u0e1a\u0e15\u0e48\u0e2d\u0e44\u0e1b: %3%/%4%\n\u0e43\u0e0a\u0e49\u0e1a\u0e31\u0e15\u0e23 1 \u0e43\u0e1a / \u0e40\u0e01\u0e47\u0e1a\u0e2a\u0e40\u0e15\u0e15\u0e31\u0e2a\u0e41\u0e25\u0e30\u0e2a\u0e01\u0e34\u0e25\u0e40\u0e14\u0e34\u0e21"),reply.resetLevel,reply.maxLevel,reply.round+1,reply.limit);
    m_pGaeaClient->GetInterface()->DoModal(text.c_str(),UI::MODAL_QUESTION,UI::OKCANCEL,UI::MODAL_GS_REBIRTH_CARD);
}
