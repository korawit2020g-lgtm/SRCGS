#pragma once
#include "../../RanLogic/FeatureSet1/ThaiText.h"
#include "../../RanLogic/FeatureSet1/AnnouncementRules.h"
#include "../../SigmaCore/String/StringFormat.h"

namespace gsfeature {
inline std::string BossNotice(const char* name, const char* map, bool born) {
    return sc::string::format(Thai(L"[Boss] %1% %2% | \u0e41\u0e1c\u0e19\u0e17\u0e35\u0e48 %3%"),
        NoticeName(name), born ? Thai(L"\u0e40\u0e01\u0e34\u0e14\u0e41\u0e25\u0e49\u0e27") : Thai(L"\u0e16\u0e39\u0e01\u0e01\u0e33\u0e08\u0e31\u0e14\u0e41\u0e25\u0e49\u0e27"), NoticeName(map));
}
inline std::string RankNotice(const char* event, unsigned int rank, const char* name,
    unsigned long long points, unsigned long long kills, unsigned long long deaths, bool hasPoints) {
    std::string text = sc::string::format(Thai(L"[%1%] \u0e2d\u0e31\u0e19\u0e14\u0e31\u0e1a %2% | %3%"), NoticeName(event), rank, NoticeName(name));
    if (hasPoints) text += sc::string::format(Thai(L" | \u0e04\u0e30\u0e41\u0e19\u0e19 %1%"), points);
    text += sc::string::format(" | Kill: %1% / Death: %2%", kills, deaths);
    return text;
}
inline std::string ScoreNotice(const char* event, unsigned int rank, const char* name, long long points, long long auth, long long captures) {
    return sc::string::format(Thai(L"[%1%] \u0e2d\u0e31\u0e19\u0e14\u0e31\u0e1a %2% | %3% | \u0e04\u0e30\u0e41\u0e19\u0e19 %4% | \u0e04\u0e23\u0e2d\u0e07 %5% / \u0e22\u0e36\u0e14 %6%"),
        NoticeName(event), rank, NoticeName(name), points, auth, captures);
}
inline std::string RandomBoxNotice(const char* character, const char* box, const char* reward, unsigned int amount) {
    return sc::string::format(Thai(L"[RandomBox] %1% \u0e40\u0e1b\u0e34\u0e14 %2% \u0e44\u0e14\u0e49\u0e23\u0e31\u0e1a %3% x%4%"),
        NoticeName(character), NoticeName(box), NoticeName(reward), amount);
}
}
