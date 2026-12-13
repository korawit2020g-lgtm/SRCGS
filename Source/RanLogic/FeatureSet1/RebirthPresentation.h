#pragma once
#include "RebirthVisualRules.h"
#include "ThaiText.h"
#include <string>

namespace gsfeature {
inline const char* RebirthRoman(unsigned round) {
    static const char* roman[]={"0","I","II","III","IV","V","VI","VII","VIII","IX","X"};
    return roman[RebirthRank(round)];
}
inline std::string RebirthTitle(unsigned round) {
    const unsigned rank=RebirthRank(round);
    if(rank==0)return std::string();
    if(rank<=2)return Thai(L"\u0e1c\u0e39\u0e49\u0e15\u0e37\u0e48\u0e19\u0e23\u0e39\u0e49");
    if(rank<=4)return Thai(L"\u0e1c\u0e39\u0e49\u0e40\u0e2b\u0e19\u0e37\u0e2d\u0e02\u0e35\u0e14\u0e08\u0e33\u0e01\u0e31\u0e14");
    if(rank<=6)return Thai(L"\u0e1c\u0e39\u0e49\u0e04\u0e23\u0e2d\u0e07\u0e1e\u0e25\u0e31\u0e07");
    if(rank<=8)return Thai(L"\u0e1c\u0e39\u0e49\u0e40\u0e1b\u0e47\u0e19\u0e15\u0e33\u0e19\u0e32\u0e19");
    if(rank==9)return Thai(L"\u0e1c\u0e39\u0e49\u0e40\u0e2b\u0e19\u0e37\u0e2d\u0e0a\u0e30\u0e15\u0e32");
    return Thai(L"\u0e08\u0e38\u0e15\u0e34\u0e2a\u0e39\u0e07\u0e2a\u0e38\u0e14");
}
inline std::string RebirthBadgeText(unsigned round) {
    return RebirthRank(round)?std::string("[")+RebirthRoman(round)+"] "+RebirthTitle(round):std::string();
}
inline std::string RebirthCounterText(unsigned round) {
    return Thai(L"\u0e08\u0e38\u0e15\u0e34 ")+std::to_string(RebirthRank(round))+"/10";
}
inline std::string RebirthEffectModeText() {
    if(RebirthVisualMode()==RebirthEffectsAll)return Thai(L"\u0e2d\u0e2d\u0e23\u0e48\u0e32: \u0e17\u0e31\u0e49\u0e07\u0e2b\u0e21\u0e14");
    if(RebirthVisualMode()==RebirthEffectsSelf)return Thai(L"\u0e2d\u0e2d\u0e23\u0e48\u0e32: \u0e15\u0e19\u0e40\u0e2d\u0e07");
    return Thai(L"\u0e2d\u0e2d\u0e23\u0e48\u0e32: \u0e1b\u0e34\u0e14");
}
}
