#include "../../RanLogic/FeatureSet1/FeatureMessages.h"
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../RanLogic/Msg/GLContrlServerMsg.h"

BOOL GLAgentServer::MsgGsGiftRequest(NET_MSG_GENERIC* packet, DWORD slot, DWORD gaea)
{
    if (!packet || packet->Size() != sizeof(gsfeature::BankRequest)) return FALSE;
    GLCharAG* sender = GetChar(gaea);
    if (!sender || sender->ClientSlot() != slot) return FALSE;
    const gsfeature::BankRequest& req = *static_cast<gsfeature::BankRequest*>(packet);
    if(req.version!=1)return FALSE;
    if (req.operation[36] || req.recipientName[CHR_ID_LENGTH] || req.count < 1 || req.count > gsfeature::CART_LIMIT) return FALSE;
    gsfeature::GiftReply reply;
    strcpy_s(reply.operation, req.operation);
    reply.recipient = req.recipient;
    strcpy_s(reply.recipientName, req.recipientName);
    std::tr1::shared_ptr<SFRIEND> friendInfo = sender->GetFriend(req.recipientName);
    GLCharAG* recipient = GetChar(req.recipientName);
    const bool buySelf=req.recipient==sender->m_CharDbNum && !strcmp(req.recipientName,sender->m_szName);
    if (!buySelf && (!friendInfo || !friendInfo->IsVALID() || friendInfo->IsBLOCK() || friendInfo->IsBETRAY()
        || friendInfo->m_ChaDbNum != req.recipient || req.recipient == sender->m_CharDbNum)
        )
        reply.result = gsfeature::GIFT_NOT_FRIEND;
    else if ((!buySelf && !friendInfo->m_Online) || !recipient || recipient->m_CharDbNum != req.recipient)
        reply.result = gsfeature::GIFT_OFFLINE;
    else {
        gsfeature::BankAuthorized authorized;
        static_cast<gsfeature::GiftRequest&>(authorized) = req;
        authorized.SetType(NET_MSG_GS_GIFT_AF); authorized.SetSize(sizeof(authorized));
        authorized.sender = sender->m_CharDbNum;
        authorized.recipientUser=recipient->m_UserDbNum;
        strcpy_s(authorized.recipientUID,recipient->m_szUserName);
        SENDTOFIELD(slot, &authorized);
        return TRUE;
    }
    SENDTOCLIENT(slot, &reply);
    return TRUE;
}

BOOL GLAgentServer::MsgGsGiftCommitted(NET_MSG_GENERIC* packet, DWORD slot, DWORD gaea)
{
    if (gaea != GAEAID_NULL || !IsFieldClientSlot(slot) || !packet || packet->Size() != sizeof(gsfeature::GiftCommitted)) return FALSE;
    gsfeature::GiftCommitted* notice = static_cast<gsfeature::GiftCommitted*>(packet);
    if (notice->senderName[CHR_ID_LENGTH]) return FALSE;
    GLCharAG* recipient = GetCharByDbNum(notice->recipient);
    if (!recipient || notice->sender==notice->recipient) return TRUE;
    GLMSG::SNET_SERVER_GENERALCHAT chat;
    chat.SETTEXT(gsfeature::Thai(L"\u0e44\u0e14\u0e49\u0e23\u0e31\u0e1a\u0e02\u0e2d\u0e07\u0e02\u0e27\u0e31\u0e0d\u0e08\u0e32\u0e01 ")
        + notice->senderName + " - ItemBank");
    msgpack::sbuffer buffer; msgpack::pack(buffer, chat);
    SENDTOCLIENT(recipient->ClientSlot(), NET_MSG_SERVER_GENERALCHAT, buffer);
    return TRUE;
}
