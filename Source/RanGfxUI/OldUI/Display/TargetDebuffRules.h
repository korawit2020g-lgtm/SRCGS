#pragma once
#include <algorithm>
#include <cmath>
#include <cfloat>

namespace gstargethud {
inline float Remaining(float age, unsigned int expiry, long long now) {
    if (expiry) {
        const double seconds = static_cast<double>(expiry) - static_cast<double>(now);
        return seconds > 0 && seconds < FLT_MAX ? static_cast<float>(seconds) : 0.0f;
    }
    return std::isfinite(age) && age > 0 && age < FLT_MAX ? age : 0.0f;
}
inline bool Allow(bool enabled, bool validSkill, bool debuff, bool enemySide,
                  bool playerCaster, unsigned int caster, unsigned int self, float remaining) {
    return enabled && validSkill && debuff && enemySide && playerCaster && caster == self
        && std::isfinite(remaining) && remaining > 0 && remaining < FLT_MAX;
}
inline float PanelLeft(float screenWidth) { return (screenWidth > 320 ? screenWidth - 320 : 0) * 0.5f; }
inline int Seconds(float remaining) { return static_cast<int>(std::ceil((std::min)(remaining, 2147483000.0f))); }
}
