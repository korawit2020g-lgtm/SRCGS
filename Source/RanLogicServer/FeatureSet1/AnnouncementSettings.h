#pragma once
#include <windows.h>
#include "../../RanLogic/FeatureSet1/AnnouncementRules.h"

namespace gsfeature {
struct AnnouncementSettings {
    bool bossSpawn, bossDeath, randomBox, eventRanking;
    size_t maxRanks;
    AnnouncementSettings() : bossSpawn(true), bossDeath(true), randomBox(true), eventRanking(true), maxRanks(10) {
        char path[MAX_PATH] = {0};
        DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
        if (!length || length >= MAX_PATH) return;
        std::string file(path, length);
        size_t slash = file.find_last_of("/\\");
        if (slash == std::string::npos) return;
        file = file.substr(0, slash + 1) + "GSAnnouncements.ini";
        bossSpawn = GetPrivateProfileIntA("Announcements", "BossSpawn", 1, file.c_str()) != 0;
        bossDeath = GetPrivateProfileIntA("Announcements", "BossDeath", 1, file.c_str()) != 0;
        randomBox = GetPrivateProfileIntA("Announcements", "RandomBox", 1, file.c_str()) != 0;
        eventRanking = GetPrivateProfileIntA("Announcements", "EventRanking", 1, file.c_str()) != 0;
        maxRanks = NoticeRankLimit(static_cast<int>(GetPrivateProfileIntA("Announcements", "MaxRanks", 10, file.c_str())));
    }
};
inline const AnnouncementSettings& NoticeSettings() {
    static const AnnouncementSettings settings;
    return settings;
}
}
