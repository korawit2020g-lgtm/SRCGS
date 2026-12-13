#pragma once
#include <limits>

namespace gsfeature {
enum { REBIRTH_LIMIT = 10, REBIRTH_DEFAULT_LEVEL = 200,
       REBIRTH_CARD_MID = 4095, REBIRTH_CARD_SID = 2047 };
inline bool IsRebirthCard(unsigned mid,unsigned sid) { return mid==REBIRTH_CARD_MID && sid==REBIRTH_CARD_SID; }
enum RebirthResult { RebirthOK, RebirthDisabled, RebirthBadSettings,
    RebirthWrongCard, RebirthNotMaxLevel, RebirthLimitReached,
    RebirthUnsafeState, RebirthPointOverflow, RebirthDatabaseError };
inline RebirthResult CheckRebirth(bool enabled, unsigned level, unsigned maxLevel,
    unsigned resetLevel, unsigned count, bool card, bool safe,
    unsigned statsPoints, unsigned skillPoints, unsigned statsPerLevel, unsigned skillPerLevel) {
    if (!enabled) return RebirthDisabled;
    if (maxLevel < 2 || resetLevel < 1 || resetLevel >= maxLevel) return RebirthBadSettings;
    if (!card) return RebirthWrongCard;
    if (count >= REBIRTH_LIMIT) return RebirthLimitReached;
    if (level != maxLevel) return RebirthNotMaxLevel;
    if (!safe) return RebirthUnsafeState;
    const unsigned long long levels = maxLevel - resetLevel;
    if (statsPoints + levels * statsPerLevel > 65535ULL ||
        skillPoints + levels * skillPerLevel > 4294967295ULL) return RebirthPointOverflow;
    return RebirthOK;
}
inline unsigned long long RebirthExtraStats(unsigned count, unsigned maxLevel,
    unsigned resetLevel, unsigned perLevel) {
    if (count > REBIRTH_LIMIT || maxLevel <= resetLevel) return 0;
    return static_cast<unsigned long long>(count) * (maxLevel - resetLevel) * perLevel;
}
inline bool RebirthSnapshotCurrent(unsigned snapshot, unsigned persisted) {
    return snapshot == persisted && snapshot <= REBIRTH_LIMIT;
}
}
