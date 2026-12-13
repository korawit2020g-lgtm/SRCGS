#pragma once
#include <limits>
#include <algorithm>
namespace gsfeature {
struct GiftBalance {
    long long refundable, nonRefundable, battle;
    GiftBalance(long long r=0,long long n=0,long long b=0):refundable(r),nonRefundable(n),battle(b){}
};
inline bool AddGiftCost(long long price,long long& total) {
    if(price<0 || total<0 || price>(std::numeric_limits<long long>::max)()-total)return false;
    total+=price;return true;
}
inline bool DebitGift(const GiftBalance& before,long long premium,long long battle,GiftBalance& after) {
    if(before.refundable<0 || before.nonRefundable<0 || before.battle<0 || premium<0 || battle<0)return false;
    long long non=(std::min)(premium,before.nonRefundable);
    if(premium-non>before.refundable || battle>before.battle)return false;
    after=GiftBalance(before.refundable-(premium-non),before.nonRefundable-non,before.battle-battle);return true;
}
}
