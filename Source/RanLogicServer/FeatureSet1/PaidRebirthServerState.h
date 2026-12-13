#pragma once
#include "PaidRebirthTransaction.h"
namespace gsfeature {
struct PaidRebirthServerState {
    PaidRebirthFeedback quote,lastReply;
    PaidRebirthTransaction transaction;
    ULONGLONG created,lastPreview;
    bool ready,completed,applied,uncertain;
    PaidRebirthServerState() : created(0),lastPreview(0),ready(false),completed(false),applied(false),uncertain(false) {}
    void Clear() { *this=PaidRebirthServerState(); }
    bool Matches(const PaidRebirthRequest& request) const {
        return request.nonce==quote.nonce && ValidPaidRebirthGuid(request.operation) &&
            SamePaidRebirthGuid(request.operation,quote.operation) && request.round==quote.round &&
            request.maxLevel==quote.maxLevel && request.resetLevel==quote.resetLevel && request.cost==quote.cost;
    }
    bool Expired(ULONGLONG now) const { return now<created || now-created>=30000ULL; }
};
}
