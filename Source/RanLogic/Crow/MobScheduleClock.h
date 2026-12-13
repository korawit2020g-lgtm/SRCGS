#pragma once

// Stored in unused GLMobSchedule::m_dwFlags bits, preserving GS .lev 0x0113.
// The minimap bit and every unrelated flag are retained by SetEndTime.
namespace MobScheduleClock
{
    const unsigned long EndEnabled = 0x40000000UL;
    const unsigned long EndMinuteMask = 0x07ff0000UL;
    inline bool ValidClock(int hour, int minute)
    { return hour >= 0 && hour < 24 && minute >= 0 && minute < 60; }
    inline int EndMinute(unsigned long flags)
    { return static_cast<int>((flags & EndMinuteMask) >> 16); }
    inline bool HasEndTime(unsigned long flags)
    { return (flags & EndEnabled) != 0 && EndMinute(flags) < 1440; }
    inline bool SetEndTime(unsigned long& flags, bool enabled, int hour, int minute)
    {
        if (enabled && !ValidClock(hour, minute)) return false;
        flags &= ~(EndEnabled | EndMinuteMask);
        if (enabled) flags |= EndEnabled | (static_cast<unsigned long>(hour * 60 + minute) << 16);
        return true;
    }
    // Local clock, same day or following day when the end clock precedes spawn.
    // elapsed uses the actual successful spawn, not process start or a failed attempt.
    inline bool ShouldExpire(unsigned long flags, int spawnHour, int spawnMinute,
                             int spawnSecond, __int64 elapsed, bool attacked)
    {
        if (attacked || !HasEndTime(flags) || !ValidClock(spawnHour, spawnMinute) ||
            spawnSecond < 0 || spawnSecond > 59 || elapsed < 0) return false;
        const int startMinute = spawnHour * 60 + spawnMinute;
        const int endMinute = EndMinute(flags);
        if (startMinute == endMinute) return false;
        int remaining = (endMinute - startMinute) * 60 - spawnSecond;
        if (endMinute < startMinute) remaining += 24 * 60 * 60;
        return elapsed >= remaining;
    }
}
