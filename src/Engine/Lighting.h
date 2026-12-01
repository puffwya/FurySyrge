#pragma once

#include <algorithm>
#include <cstdint>

namespace Lighting {

inline float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

// Multiply RGB channels by light (0..1), preserve alpha.
inline uint32_t shadeColor(uint32_t argb, float light) {
    light = clamp01(light);
    if (light >= 0.999f) return argb;
    const uint32_t a = argb & 0xFF000000u;
    const uint32_t r = static_cast<uint32_t>(((argb >> 16) & 0xFFu) * light);
    const uint32_t g = static_cast<uint32_t>(((argb >> 8)  & 0xFFu) * light);
    const uint32_t b = static_cast<uint32_t>(( argb        & 0xFFu) * light);
    return a | (r << 16) | (g << 8) | b;
}

// Gentle distance attenuation. factor=0 disables attenuation (returns 1).
inline float distanceAtten(float dist, float factor = 0.02f) {
    if (factor <= 0.0f) return 1.0f;
    // Smooth falloff: 1 at dist=0, ~0.55 at dist=7, ~0.2 at dist=15.
    return 1.0f / (1.0f + dist * dist * factor);
}

// Combine base tile light with distance attenuation.
inline float sampleLight(float baseLight, float dist, float distFactor = 0.02f) {
    return clamp01(baseLight * distanceAtten(dist, distFactor));
}

struct DynamicLight {
    float x = 0.0f, y = 0.0f, z = 0.5f;
    float radius = 4.0f;
    float intensity = 1.0f;
    float ttl = 0.0f; // seconds remaining; <0 means permanent
};

inline float dynamicLightAt(float wx, float wy, float wz,
                            const DynamicLight* lights, int count) {
    float add = 0.0f;
    for (int i = 0; i < count; ++i) {
        const DynamicLight& l = lights[i];
        float dx = wx - l.x;
        float dy = wy - l.y;
        float dz = (wz - l.z) * 0.5f; // soften vertical influence
        float d2 = dx * dx + dy * dy + dz * dz;
        float r2 = l.radius * l.radius;
        if (d2 >= r2) continue;
        float t = 1.0f - (d2 / r2);
        add += t * t * l.intensity;
    }
    return add;
}

} // namespace Lighting
