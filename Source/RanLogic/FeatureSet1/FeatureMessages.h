#pragma once
#include "../s_NetGlobal.h"
#include "../Character/GLCharData.h"

namespace gsfeature {
enum { CART_LIMIT = 10, DROP_PAGE_SIZE = 64 };
enum GiftResult { GIFT_OK = 0, GIFT_NOT_FRIEND = 1, GIFT_OFFLINE = 2,
    GIFT_NOT_SELLING = 3, GIFT_NO_POINTS = 4, GIFT_DATABASE_ERROR = 5, GIFT_INVALID = 6, GIFT_UNKNOWN = 7 };

#pragma pack(push, 1)
struct GiftRequest : NET_MSG_GENERIC {
    char operation[37];
    DWORD recipient;
    char recipientName[CHR_ID_LENGTH + 1];
    WORD count;
    SNATIVEID items[CART_LIMIT];
    GiftRequest() : NET_MSG_GENERIC(NET_MSG_GS_GIFT_CA, sizeof(GiftRequest)), recipient(0), count(0) {
        ZeroMemory(operation, sizeof(operation)); ZeroMemory(recipientName, sizeof(recipientName));
        for (int i = 0; i < CART_LIMIT; ++i) items[i] = NATIVEID_NULL();
    }
};
struct GiftAuthorized : GiftRequest {
    DWORD sender;
    GiftAuthorized() : sender(0) { SetType(NET_MSG_GS_GIFT_AF); dwSize = sizeof(GiftAuthorized); }
};
// Size/version-discriminated checkout; old mail clients/servers fail closed.
struct BankRequest : GiftRequest {
    WORD version;
    BankRequest() : version(1) { dwSize=sizeof(BankRequest); }
};
struct BankAuthorized : GiftAuthorized {
    WORD version;
    DWORD recipientUser;
    char recipientUID[USR_ID_LENGTH+1];
    BankAuthorized() : version(1),recipientUser(0) {
        dwSize=sizeof(BankAuthorized);ZeroMemory(recipientUID,sizeof(recipientUID));
    }
};
struct GiftReply : NET_MSG_GENERIC {
    char operation[37];
    DWORD recipient;
    char recipientName[CHR_ID_LENGTH + 1];
    WORD result;
    GiftReply() : NET_MSG_GENERIC(NET_MSG_GS_GIFT_FC, sizeof(GiftReply)), recipient(0), result(GIFT_INVALID) {
        ZeroMemory(operation, sizeof(operation)); ZeroMemory(recipientName, sizeof(recipientName));
    }
};
struct GiftCommitted : NET_MSG_GENERIC {
    DWORD sender, recipient;
    char senderName[CHR_ID_LENGTH + 1];
    GiftCommitted() : NET_MSG_GENERIC(NET_MSG_GS_GIFT_COMMITTED, sizeof(GiftCommitted)), sender(0), recipient(0) {
        ZeroMemory(senderName, sizeof(senderName));
    }
};
struct BossRequest : NET_MSG_GENERIC {
    DWORD request;
    SNATIVEID map;
    BossRequest() : NET_MSG_GENERIC(NET_MSG_GS_BOSS_CF, sizeof(BossRequest)), request(0), map(NATIVEID_NULL()) {}
};
struct BossRow : NET_MSG_GENERIC {
    DWORD request;
    SNATIVEID map, boss;
    DWORD layer, slot;
    BOOL alive, timed;
    float seconds;
    char mapName[128], name[CHAR_SZNAME], skin[260];
    DWORD hp, damageMin, damageMax, defense, moneyMin, moneyMax, level;
    BossRow() : NET_MSG_GENERIC(NET_MSG_GS_BOSS_ROW_FC, sizeof(BossRow)), request(0), map(NATIVEID_NULL()),
        boss(NATIVEID_NULL()), layer(0), slot(0), alive(FALSE), timed(FALSE), seconds(0), hp(0),
        damageMin(0), damageMax(0), defense(0), moneyMin(0), moneyMax(0), level(0) {
        ZeroMemory(mapName, sizeof(mapName)); ZeroMemory(name, sizeof(name)); ZeroMemory(skin, sizeof(skin));
    }
};
struct BossEnd : NET_MSG_GENERIC {
    DWORD request;
    SNATIVEID map;
    BossEnd() : NET_MSG_GENERIC(NET_MSG_GS_BOSS_END_FC, sizeof(BossEnd)), request(0), map(NATIVEID_NULL()) {}
};
// Size-discriminated extensions keep the existing boss packet IDs and layouts intact.
// Older FieldServers reject the extended request; a timeout must never hide a map.
struct BossMapRequest : BossRequest {
    WORD version;
    BossMapRequest() : version(1) { dwSize = sizeof(BossMapRequest); }
};
struct BossMapReply : BossEnd {
    BOOL known, hasBoss;
    BossMapReply() : known(FALSE), hasBoss(FALSE) { dwSize = sizeof(BossMapReply); }
};
struct BossDropRequest : NET_MSG_GENERIC {
    DWORD request;
    SNATIVEID map, boss;
    BossDropRequest() : NET_MSG_GENERIC(NET_MSG_GS_BOSS_DROP_CF, sizeof(BossDropRequest)), request(0),
        map(NATIVEID_NULL()), boss(NATIVEID_NULL()) {}
};
struct BossDrops : NET_MSG_GENERIC {
    DWORD request;
    SNATIVEID map, boss;
    WORD count;
    BOOL last;
    SNATIVEID items[DROP_PAGE_SIZE];
    BossDrops() : NET_MSG_GENERIC(NET_MSG_GS_BOSS_DROP_FC, sizeof(BossDrops)), request(0), map(NATIVEID_NULL()),
        boss(NATIVEID_NULL()), count(0), last(FALSE) {
        for (int i = 0; i < DROP_PAGE_SIZE; ++i) items[i] = NATIVEID_NULL();
    }
};
#pragma pack(pop)
MIN_STATIC_ASSERT(sizeof(GiftAuthorized) <= NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(BankAuthorized) <= NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(BossRow) <= NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(BossDrops) <= NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(BossMapRequest) <= NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(BossMapReply) <= NET_DATA_BUFSIZE);
MIN_STATIC_ASSERT(sizeof(BossMapRequest) == sizeof(BossRequest) + sizeof(WORD));
MIN_STATIC_ASSERT(sizeof(BossMapReply) == sizeof(BossEnd) + 2 * sizeof(BOOL));
}
