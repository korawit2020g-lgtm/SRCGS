#pragma once

#include <cmath>

// Time-based motion and bounded placement, independent of Direct3D.
namespace DamageDisplayMotion
{
    // Ordinary digits and MISS stay at 50%; only the special words use 100%.
    static const float DisplayScale = 0.50f;
    static const float SpecialTextScale = 1.00f;
    static const float ImpactDuration = 0.24f;
    static const float Lifetime = 0.70f;
    static const float MovingDelay = 0.08f;
    static const float Velocity = 48.0f;
    static const float Acceleration = 24.0f;

    struct Offset { float x, y; };

    inline float ImpactAmplitude(int damage, bool specialHit)
    {
        if (!specialHit || damage <= 0) return 0.0f;
        // Local label shake only: no camera/HUD movement, capped for readability.
        const float strength = damage < 10000 ? float(damage) / 10000.0f : 1.0f;
        return 3.0f + 3.0f * strength;
    }

    inline Offset ImpactOffset(float elapsed, float amplitude)
    {
        if (amplitude <= 0.0f || elapsed <= 0.0f || elapsed >= ImpactDuration)
            return Offset { 0.0f, 0.0f };
        const float remaining = 1.0f - elapsed / ImpactDuration;
        const float envelope = remaining * remaining;
        const float phase = 6.283185307f * elapsed;
        return Offset { amplitude * envelope * std::sin(phase * 9.0f),
            amplitude * 0.45f * envelope * std::sin(phase * 13.0f) };
    }

    inline Offset ImpactStep(float elapsed, float amplitude, float& previousX, float& previousY)
    {
        const Offset current = ImpactOffset(elapsed, amplitude);
        const Offset delta = { current.x - previousX, current.y - previousY };
        previousX = current.x;
        previousY = current.y;
        return delta;
    }

    inline float RiseStep(float totalTime, float deltaTime, float delay,
        float acceleration, float& velocity)
    {
        if (deltaTime <= 0.0f) return 0.0f;
        const float end = totalTime < Lifetime ? totalTime : Lifetime;
        const float previous = totalTime - deltaTime;
        const float begin = previous > delay ? previous : delay;
        const float activeTime = end > begin ? end - begin : 0.0f;
        const float distance = velocity * activeTime + 0.5f * acceleration * activeTime * activeTime;
        velocity += acceleration * activeTime;
        return distance;
    }

    struct Rect
    {
        float x, y, width, height;
    };

    inline float Clamp(float value, float maximum)
    {
        if (maximum < 0.0f) maximum = 0.0f;
        return value < 0.0f ? 0.0f : (value > maximum ? maximum : value);
    }

    inline Rect PlaceAnchored(float anchorX, float anchorY, float width, float height,
        float screenWidth, float screenHeight)
    {
        // Keep every hit centered above its own source anchor. Do not distribute
        // labels into columns/rows or move them to avoid other damage labels.
        return Rect { Clamp(anchorX - width * 0.5f, screenWidth - width),
            Clamp(anchorY - height - 8.0f, screenHeight - height), width, height };
    }
}
