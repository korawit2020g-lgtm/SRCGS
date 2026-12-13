#pragma once
#include "../../RanLogic/FeatureSet1/WindowLayout.h"

// Include GLCharDefine.h first: these are existing class IDs, not new protocol values.
namespace gsfeature {
enum { RANKING_TAB_COUNT = 11, RANKING_ROWS_PER_PAGE = 10 };
inline unsigned int RankingClassMask(int page) {
    switch (page) {
    case 4: return GLCC_FIGHTER;
    case 5: return GLCC_ARMS;
    case 6: return GLCC_ARCHER;
    case 7: return GLCC_SPIRIT;
    case 8: return GLCC_EXTREME;
    case 9: return GLCC_SCIENTIST;
    case 10: return GLCC_ASSASSIN;
    case 11: return GLCC_TRICKER; // Display name: Magician in the current client catalog.
    default: return 0;
    }
}
inline bool RankingClassMatches(int page, unsigned int characterClass) {
    const unsigned int mask = RankingClassMask(page);
    // Database entries contain one gender-specific bit, not a combined class/tool mask.
    return characterClass && !(characterClass & (characterClass - 1)) && (characterClass & mask) != 0;
}
inline int RankingTabWordIndex(int tab) {
    if (tab < 0 || tab >= 9) return -1;
    return tab < 3 ? tab : tab + 1; // Skip the unused "Club" label in the existing catalog.
}
inline const char* RankingExtraTabLabel(int tab) {
    return tab == 9 ? "Assassin" : tab == 10 ? "Magician" : "";
}
inline WindowRect RankingTabRect(int tab) {
    if (tab < 0 || tab >= RANKING_TAB_COUNT) return WindowRect(0,0,0,0);
    float x = 7;
    for (int i = 0; i < tab; ++i) x += (i < 3 ? 68.f : i < 9 ? 36.f : 64.f) + 3;
    return WindowRect(x,22,tab < 3 ? 68.f : tab < 9 ? 36.f : 64.f,19);
}
inline int RankingPageCount(size_t rows) {
    return rows ? static_cast<int>((rows - 1) / RANKING_ROWS_PER_PAGE + 1) : 1;
}
inline bool RankingIconIndexValid(int index) { return index >= 0 && index < GLCI_NUM_TRICKER; }
}
