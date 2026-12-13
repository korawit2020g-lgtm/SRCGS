#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

namespace gsfeature {
// RandomRegen groups share one chosen schedule. Unchosen point timers are not ticking.
template<class Schedule>
Schedule* SelectedBossSchedule(const std::vector<Schedule*>& points,unsigned long selected) {
    if(selected<points.size() && points[selected])return points[selected];
    // Keep a configured row before the manager chooses its first point; do not write a selection.
    for(size_t i=0;i<points.size();++i)if(points[i])return points[i];
    return NULL;
}
inline bool ReadBossTimer(bool enabled,float remaining,float& seconds) {
    seconds=0;
    if(!enabled || !std::isfinite(remaining))return false;
    seconds=remaining>0?remaining:0;
    return true;
}
}
