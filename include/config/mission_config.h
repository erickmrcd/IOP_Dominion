#pragma once

#include "core/mission_types.h"

namespace iop::config::mission {

// SOLO BANCADA: sustituir por las coordenadas/contraseñas de la organizacion.
// Coordenadas numericas sin separadores; conservar los ceros iniciales del plano.
// Una ubicacion del plano no representa un nodo fisico de la red LoRa.
constexpr DownloadMissionConfig kDemoMission = {
    3, 15UL * 60UL * 1000UL, true,
    {{"101", "1111"}, {"202", "2222"}, {"303", "3333"}}};

}  // namespace iop::config::mission
