#pragma once
#include <atomic>

// Independent of combat decisions and bounded to ten checks per second.
// now is a monotonic millisecond clock, not the wall-clock grant expiry.
namespace gsaifarm {
inline bool FarmPotionDue(unsigned long long now, unsigned long long& due) {
    if (now < due) return false;
    due = now + 100;
    return true;
}
// Actor state belongs to its update thread; the Field-wide rate gate is atomic.
inline bool FarmPotionShouldLog(unsigned long long now, unsigned long long& actorDue,
                                std::atomic<unsigned long long>& globalDue) {
    unsigned long long observed=globalDue.load(std::memory_order_relaxed);
    if(now<actorDue || now<observed ||
       !globalDue.compare_exchange_strong(observed,now+250,std::memory_order_relaxed)) return false;
    actorDue=now+15000;
    return true;
}
}
