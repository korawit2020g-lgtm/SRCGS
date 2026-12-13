#pragma once
#include "../s_NetGlobal.h"
#include <cstring>

namespace gspassword {
enum Result { OK=0, BAD_CREDENTIALS=1, ONLINE_ACCOUNT=2, RATE_LIMIT=3, INVALID_INPUT=4, SERVICE_ERROR=5 };
// Separate packet IDs: existing login/PIN protocols and their numbers are unchanged.
struct Request : NET_MSG_GENERIC {
    ULONGLONG nonce;
    char id[32], oldPassword[32], newPassword[32], confirmation[32];
    Request() : NET_MSG_GENERIC(NET_MSG_GS_CHANGE_PASSWORD_CA, sizeof(Request)), nonce(0) {
        ZeroMemory(id, sizeof(id)); ZeroMemory(oldPassword, sizeof(oldPassword));
        ZeroMemory(newPassword, sizeof(newPassword)); ZeroMemory(confirmation, sizeof(confirmation));
    }
};
struct Feedback : NET_MSG_GENERIC {
    ULONGLONG nonce;
    int result;
    Feedback() : NET_MSG_GENERIC(NET_MSG_GS_CHANGE_PASSWORD_FB, sizeof(Feedback)), nonce(0), result(SERVICE_ERROR) {
        // Clear trailing alignment padding as well: never send stack residue.
        ZeroMemory(this,sizeof(Feedback)); dwSize=sizeof(Feedback);
        nType=NET_MSG_GS_CHANGE_PASSWORD_FB; result=SERVICE_ERROR;
    }
};
inline bool Printable(const char* text, size_t capacity, size_t minimum, size_t maximum) {
    if (!text) return false;
    for (size_t i=0; i<capacity; ++i) {
        unsigned char value=static_cast<unsigned char>(text[i]);
        if (!value) return i>=minimum && i<=maximum;
        if (value<33 || value>126) return false;
    }
    return false;
}
inline bool Valid(const Request& r) {
    return r.nonce && Printable(r.id,sizeof(r.id),1,12) &&
        Printable(r.oldPassword,sizeof(r.oldPassword),1,16) &&
        Printable(r.newPassword,sizeof(r.newPassword),4,16) &&
        Printable(r.confirmation,sizeof(r.confirmation),4,16) &&
        !strcmp(r.newPassword,r.confirmation) && strcmp(r.oldPassword,r.newPassword)!=0;
}
inline bool ValidCipher(const char* text, size_t capacity) {
    // minTea rounds up the ciphertext length. Reject before its unbounded copy.
    size_t count=capacity;
    while (count && text[count-1]==0) --count;
    count=(count+3)&~size_t(3);
    return count>=8 && count<capacity;
}
struct Wipe {
    void* data; size_t size;
    Wipe(void* p, size_t n) : data(p), size(n) {}
    ~Wipe() { SecureZeroMemory(data,size); }
private: Wipe(const Wipe&); Wipe& operator=(const Wipe&);
};
}
