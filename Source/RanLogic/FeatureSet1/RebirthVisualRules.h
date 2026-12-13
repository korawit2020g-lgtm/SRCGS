#pragma once
#include <cmath>
#include <cstdint>

namespace gsfeature {
enum { REBIRTH_VISUAL_LIMIT=10, REBIRTH_ROUND_UNSET=65535 };
enum RebirthEffectMode { RebirthEffectsAll,RebirthEffectsSelf,RebirthEffectsOff };
inline unsigned RebirthRank(unsigned round) { return round<=REBIRTH_VISUAL_LIMIT?round:0; }
inline bool LevelLabelChanged(unsigned previous,unsigned current) { return previous!=current; }
inline bool IsRebirthLevelPacket(unsigned round) { return round!=REBIRTH_ROUND_UNSET; }
inline bool AcceptRebirthLevel(unsigned currentRound,unsigned newRound,unsigned oldLevel,unsigned newLevel) {
    return newRound>=1 && newRound<=REBIRTH_VISUAL_LIMIT && newRound>currentRound &&
        newLevel>=1 && newLevel<oldLevel;
}
struct RebirthStyle {
    unsigned rank,rgb;
    unsigned rings,sparks;
    bool crown;
};
inline RebirthStyle GetRebirthStyle(unsigned round) {
    static const unsigned colors[11]={0,0xC5D2E0,0x91DCFF,0x54C9FF,0x39E7EE,
        0xAD8DFF,0xD69AFF,0xFFD367,0xFFE399,0xFF836D,0xFFF1BB};
    const unsigned r=RebirthRank(round);
    RebirthStyle style={r,colors[r],r>=5?1u:0u,r>=3?(r>=7?4u:2u):0u,r==10};
    if(r>=8)style.rings=2;
    return style;
}
inline double RebirthPhase(std::uint64_t milliseconds) {
    return (milliseconds%6000)/6000.0;
}
inline unsigned RebirthGlowAlpha(unsigned rank,double phase) {
    if(!RebirthRank(rank)||!std::isfinite(phase))return 0;
    return 85+static_cast<unsigned>(35*(0.5+0.5*std::sin(phase*6.283185307179586)));
}
struct RebirthBadgeRect { float x,y,width,height; };
inline RebirthBadgeRect RebirthBadgeBounds(float groupWidth) {
    RebirthBadgeRect rect={0,0,groupWidth,18};return rect;
}
inline RebirthEffectMode& RebirthVisualMode() { static RebirthEffectMode mode=RebirthEffectsAll;return mode; }
inline void CycleRebirthVisualMode() { RebirthVisualMode()=static_cast<RebirthEffectMode>((RebirthVisualMode()+1)%3); }
inline bool RebirthEffectsVisible(bool self) {
    return RebirthVisualMode()==RebirthEffectsAll || (self && RebirthVisualMode()==RebirthEffectsSelf);
}
inline std::uint64_t& RebirthCelebrationUntil() {static std::uint64_t until=0;return until;}
inline void BeginRebirthCelebration(unsigned round,std::uint64_t now) {
    RebirthCelebrationUntil()=RebirthRank(round)?now+3000:0;
}
inline bool RebirthCelebrating(bool self,std::uint64_t now) {
    return self && RebirthCelebrationUntil()>now && RebirthCelebrationUntil()-now<=3000;
}
}
