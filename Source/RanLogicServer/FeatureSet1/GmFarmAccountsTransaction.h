#pragma once
#include <windows.h>
#include <string>

namespace gsaifarm {
enum DbMode { Claim=0, Renew=1, ReleaseLease=2, MarkSaved=3 };
enum DbResult { DbOK=0, NoAccount=1, LeaseLost=2, AccountNotIsolated=3, DatabaseError=4, BadRequest=5 };
struct PotionGrant {
    bool found;
    std::string itemUuid;
    __int64 issuedUtc, expiresUtc;
    PotionGrant():found(false),issuedUtc(0),expiresUtc(0){}
};
struct Transaction {
    DbMode mode;
    DWORD ownerCharacter,job,sex,user,character;
    std::string token;
    Transaction():mode(Claim),ownerCharacter(0),job(0),sex(0),user(0),character(0){}
};
}
