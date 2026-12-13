#pragma once
#include "../../RanLogic/FeatureSet1/PaidRebirthProtocol.h"
#include <string>
namespace gsfeature {
struct PaidRebirthConfig {
    bool enabled; unsigned resetLevel;
    PaidRebirthConfig() : enabled(false),resetLevel(PAID_REBIRTH_RESET_LEVEL) {
        char exe[MAX_PATH]={}; const DWORD count=GetModuleFileNameA(NULL,exe,MAX_PATH);
        if(!count || count>=MAX_PATH)return;
        std::string path(exe); const size_t slash=path.find_last_of("\\/");
        if(slash==std::string::npos)return;
        path.resize(slash+1);path+="GSPaidRebirth.ini";
        enabled=GetPrivateProfileIntA("PaidRebirth","Enabled",0,path.c_str())==1;
        resetLevel=GetPrivateProfileIntA("PaidRebirth","ResetLevel",PAID_REBIRTH_RESET_LEVEL,path.c_str());
    }
};
inline const PaidRebirthConfig& PaidRebirthSettings() { static const PaidRebirthConfig config;return config; }
}
