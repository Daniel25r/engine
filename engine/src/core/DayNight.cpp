#include "titan/core/DayNight.h"

#include <cmath>

#include "titan/core/Components.h"
#include "titan/core/Scene.h"

namespace titan {

namespace {
struct Key {
    float hour;
    uint32_t zenith, horizon, sun;
    float intensity, ambient;
};
// Paleta por horas (sRGB). La luz de noche es la de la luna: tenue y azulada.
const Key kKeys[] = {
    {0.0f, 0x050816, 0x0E1428, 0x6E7FB8, 0.14f, 0.35f}, {5.0f, 0x0A1030, 0x241C3A, 0x7080C0, 0.12f, 0.38f},
    {6.0f, 0x1C2A55, 0xE8945A, 0xFF9A55, 0.35f, 0.5f},  {7.5f, 0x3D6FB8, 0xF2C69A, 0xFFD3A0, 0.85f, 0.8f},
    {12.0f, 0x2F6DB5, 0xB8D4EC, 0xFFF4E0, 1.1f, 1.0f},  {16.5f, 0x356AB0, 0xF0C9A0, 0xFFE0B0, 0.95f, 0.9f},
    {18.0f, 0x2A3570, 0xFF7A3D, 0xFF7A3A, 0.5f, 0.55f},  {19.5f, 0x0B1030, 0x2A2450, 0x7080C0, 0.13f, 0.38f},
    {24.0f, 0x050816, 0x0E1428, 0x6E7FB8, 0.14f, 0.35f},
};
Color lerp(Color a, Color b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1}; }
} // namespace

DayNightState evaluateDayNight(float hour, float azimuth) {
    hour = std::fmod(std::fmod(hour, 24.0f) + 24.0f, 24.0f);
    size_t i = 0;
    while (i + 2 < sizeof(kKeys) / sizeof(kKeys[0]) && hour > kKeys[i + 1].hour) ++i;
    const Key& a = kKeys[i];
    const Key& b = kKeys[i + 1];
    float t = (hour - a.hour) / std::max(b.hour - a.hour, 1e-4f);
    t = t * t * (3 - 2 * t);
    DayNightState s;
    s.zenith = lerp(Color::hex(a.zenith), Color::hex(b.zenith), t);
    s.horizon = lerp(Color::hex(a.horizon), Color::hex(b.horizon), t);
    s.fog = s.horizon;
    s.sun = lerp(Color::hex(a.sun), Color::hex(b.sun), t);
    s.sunIntensity = a.intensity + (b.intensity - a.intensity) * t;
    s.ambient = a.ambient + (b.ambient - a.ambient) * t;
    // El sol sale a las 6, está en lo más alto a las 12 y se pone a las 18; de noche ilumina la luna (simétrica).
    const float sunElevation = std::sin((hour - 6.0f) / 12.0f * kPi) * 65.0f;
    s.moon = sunElevation < 2.0f;
    s.elevation = s.moon ? std::max(15.0f, std::fabs(std::sin((hour - 18.0f) / 12.0f * kPi)) * 50.0f) : sunElevation;
    s.azimuth = azimuth + (hour - 12.0f) * 15.0f; // 15° por hora, de este a oeste
    return s;
}

void applyDayNight(Scene& scene, const DayNight& dn) {
    const DayNightState s = evaluateDayNight(dn.hour, dn.azimuth);
    World& w = scene.world();
    w.each<Environment>([&](Entity, Environment& e) {
        e.skyZenith = s.zenith;
        e.skyHorizon = s.horizon;
        e.fogColor = s.fog;
        e.ambientIntensity = s.ambient * dn.ambientScale;
    });
    bool done = false;
    w.each<Light>([&](Entity le, Light& l) {
        if (done || l.type != Light::Type::Directional) return;
        done = true;
        l.color = s.sun;
        l.intensity = s.sunIntensity;
        // La luz direccional ilumina hacia su -Z: inclinación hacia abajo = elevación.
        scene.transform(le).setEulerDegrees({-s.elevation, s.azimuth, 0});
    });
}

} // namespace titan
