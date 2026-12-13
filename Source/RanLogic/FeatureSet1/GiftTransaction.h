#pragma once
#include "../Character/GLCharData.h"

namespace gsfeature {
// Values are supplied by the authoritative field/agent, never by the UI.
struct GiftTransaction {
    std::string operation, senderName, recipientName, itemKeys, senderUID, recipientUID;
    DWORD sender, senderUser, recipient, recipientUser;
    WORD count;
    CHARACTER_POINT before, after;
    GiftTransaction() : sender(0), senderUser(0), recipient(0), recipientUser(0), count(0) {}
};
}
