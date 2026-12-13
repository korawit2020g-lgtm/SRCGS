#pragma once
#include "../../RanLogic/FeatureSet1/PaidRebirthProtocol.h"
namespace gsfeature {
struct PaidRebirthTransaction {
    GUID operation;
    DWORD mode,user,character,round,maxLevel,resetLevel;
    WORD dex,intel,strong,power,spirit,strength,statsRemain;
    DWORD skillPoint,statsPerLevel;
    LONGLONG expectedPremium,expectedBattle,currentPremium,currentBattle;
    DWORD committedRound;
    bool replay;
    PaidRebirthTransaction() : operation(),mode(PaidRebirthPreview),user(0),character(0),round(0),
        maxLevel(0),resetLevel(PAID_REBIRTH_RESET_LEVEL),dex(0),intel(0),strong(0),power(0),spirit(0),
        strength(0),statsRemain(0),skillPoint(0),statsPerLevel(0),expectedPremium(-1),expectedBattle(-1),
        currentPremium(-1),currentBattle(-1),committedRound(0),replay(false) {}
};
}
