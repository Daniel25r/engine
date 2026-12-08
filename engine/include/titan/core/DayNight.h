#pragma once
// Ciclo de día y noche: la hora mueve el sol (o la luna, de noche) y cambia los colores del cielo, la niebla, el sol y
// la luz ambiental con una paleta por horas (noche, amanecer, mañana, mediodía, tarde, atardecer, anochecer).
#include "titan/core/Math.h"

namespace titan {

class Scene;
struct DayNight;

struct DayNightState {
    Color zenith, horizon, fog, sun;
    float sunIntensity = 1, ambient = 1;
    float elevation = 45;   // grados sobre el horizonte de la luz que ilumina (sol o luna)
    float azimuth = 0;      // grados
    bool moon = false;      // de noche ilumina la luna
};

// Estado para una hora (0..24) y la orientación del recorrido del sol (grados).
DayNightState evaluateDayNight(float hour, float azimuth);
// Aplica la hora a la escena: Environment (cielo, niebla, ambiente) y la primera luz direccional (giro, color).
void applyDayNight(Scene& scene, const DayNight& dn);

} // namespace titan
