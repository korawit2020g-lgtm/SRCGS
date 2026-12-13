#pragma once
#include <cmath>
#include <cstdint>

namespace gshuntloot
{
inline bool OwnReservation(bool monsterDrop, bool individual, bool locked, std::uint32_t holder,
    std::uint32_t actor, std::uint32_t invalid)
{
    return monsterDrop && individual && !locked && holder == actor && actor != invalid;
}

inline bool WithinRange(float distanceSquared, float limitSquared)
{
    return std::isfinite(distanceSquared) && std::isfinite(limitSquared) &&
        distanceSquared >= 0.f && limitSquared > 0.f && distanceSquared <= limitSquared;
}

struct Attempt
{
    bool money;
    std::uint32_t id;
    float age;
};

inline bool SameDrop(const Attempt& old, bool money, std::uint32_t id, float age)
{
    return old.money == money && old.id == id && std::isfinite(age) && age >= old.age;
}
}
