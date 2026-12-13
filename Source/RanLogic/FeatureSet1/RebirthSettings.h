#pragma once
#include "RebirthRules.h"
#include <windows.h>
#include <string>
namespace gsfeature {
struct RebirthConfig {
    bool enabled;
    unsigned resetLevel;
    RebirthConfig() : enabled(false), resetLevel(REBIRTH_DEFAULT_LEVEL) {
        char exe[MAX_PATH] = {};
        const DWORD length = GetModuleFileNameA(NULL, exe, MAX_PATH);
        if (!length || length >= MAX_PATH) return;
        std::string path(exe);
        const size_t slash = path.find_last_of("\\/");
        if (slash == std::string::npos) return;
        path.resize(slash + 1); path += "GSRebirth.ini";
        // Missing settings disable the feature. Invalid level never silently becomes 1.
        enabled = GetPrivateProfileIntA("Rebirth", "Enabled", 0, path.c_str()) == 1;
        resetLevel = GetPrivateProfileIntA("Rebirth", "ResetLevel", REBIRTH_DEFAULT_LEVEL, path.c_str());
    }
};
inline const RebirthConfig& RebirthSettings() { static const RebirthConfig config; return config; }

}
